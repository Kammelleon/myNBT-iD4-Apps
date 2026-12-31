// SPDX-License-Identifier: GPL-3.0-only
const { app, dialog, net } = require('electron');
const os = require('node:os');
const { dirname, join } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { registerHandlers } = require('./ipc');
const { REPLACES } = require('./manager-swap');
const { ownInstall } = require('./own-install');
const { sessionLog } = require('./session-log');
const { ManagerUpdater } = require('./updater');
const { openWindow } = require('./window');

// a browser opened from here must not pass it on to a Manager that is downloaded and started there
const replaced = process.env[REPLACES];
delete process.env[REPLACES];

// a second copy would write the same files on the head unit at the same time; a new version starts beside the old one
// and takes the lock when that closes
if (!replaced && !app.requestSingleInstanceLock()) app.exit(0);

let shown;
app.on('second-instance', (_event, _args, _folder, data) => {
  if (data?.newVersion || !shown || shown.isDestroyed()) return;
  if (shown.isMinimized()) shown.restore();
  shown.focus();
});

async function takeLock() {
  for (let tries = 0; tries < 50; tries += 1) {
    if (app.requestSingleInstanceLock({ newVersion: true })) return;
    await delay(200);
  }
  // another Manager was opened in between and stays the only one
  app.exit(0);
}

// a copy run from source has no updates
function updater() {
  const kind = app.isPackaged && ownInstall({ platform: process.platform, arch: process.arch, env: process.env,
    execPath: app.getPath('exe') });
  if (!kind) return null;
  return new ManagerUpdater({ version: app.getVersion(), kind, exe: replaced || kind.path, replaces: Boolean(replaced),
    folder: join(app.getPath('userData'), 'update'), fetch: (url, options) => net.fetch(url, options), takeLock });
}

// the file the user opened; an AppImage runs from a read-only mount and names its own file in APPIMAGE
const openedFile = () => process.env.APPIMAGE ?? app.getPath('exe');

// next to the exe the user opened; a copy run from source keeps its logs in build
function startLog(root) {
  const beside = replaced ? dirname(replaced) : process.env.PORTABLE_EXECUTABLE_DIR ??
    (app.isPackaged ? dirname(openedFile()) : join(root, 'build'));
  // a Mac app must not write into its own bundle, and next to it is mostly the shared Applications folder
  const own = process.platform === 'darwin' && app.isPackaged ? [] : [join(beside, 'mynbt/logs')];
  const journal = sessionLog({ folders: [...own, join(app.getPath('userData'), 'logs')] });
  const system = { win32: 'Windows', darwin: 'macOS', linux: 'Linux' }[process.platform] ?? process.platform;
  journal.write(`myNBT Apps Manager ${app.getVersion()}, ${system} ${os.release()} ${os.arch()}, started ${new Date().toISOString()}`);
  process.on('uncaughtExceptionMonitor', error => journal.failure('Unexpected error', error));
  process.on('unhandledRejection', error => journal.failure('Unhandled rejection', error));
  app.on('render-process-gone', (_event, _contents, details) => journal.write(`The window's process ended: ${details.reason}`));
  app.on('quit', (_event, code) => journal.write(`Closed (${code}).`));
  return journal;
}

app.whenReady().then(() => {
  const root = app.getAppPath();
  const journal = startLog(root);
  const payload = app.isPackaged ? join(process.resourcesPath, 'payload') : join(root, 'build/payload');
  const handlers = registerHandlers({ root, payload, userData: app.getPath('userData'), updates: updater(), journal,
    quit: () => app.exit(0) });
  const { window, loaded } = openWindow(root);
  shown = window;
  window.webContents.on('console-message', ({ level, message }) => {
    if (level === 'error' || level === 'warning') journal.write(`Window ${level}: ${message}`);
  });
  window.on('close', event => {
    if (!handlers.isBusy()) return;
    event.preventDefault();
    dialog.showMessageBox(window, {
      type: 'warning',
      message: 'Wait until the head unit operation finishes.',
      detail: 'Closing now could leave the app half installed on the head unit.',
    });
  });
  return loaded;
}).catch(error => {
  console.error(error.message);
  app.exit(1);
});

app.on('window-all-closed', () => app.quit());
