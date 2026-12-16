// SPDX-License-Identifier: GPL-3.0-only
const { app, dialog, net } = require('electron');
const { join } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { registerHandlers } = require('./ipc');
const { REPLACES } = require('./manager-swap');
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

// only the portable exe can replace itself; a copy run from source or unpacked has no updates
function updater() {
  const own = process.env.PORTABLE_EXECUTABLE_FILE;
  if (!app.isPackaged || !own) return null;
  return new ManagerUpdater({ version: app.getVersion(), exe: replaced || own, replaces: Boolean(replaced),
    folder: join(app.getPath('userData'), 'update'), fetch: (url, options) => net.fetch(url, options), takeLock });
}

app.whenReady().then(() => {
  const root = app.getAppPath();
  const payload = app.isPackaged ? join(process.resourcesPath, 'payload') : join(root, 'build/payload');
  const handlers = registerHandlers({ root, payload, userData: app.getPath('userData'), updates: updater(),
    quit: () => app.exit(0) });
  const { window, loaded } = openWindow(root);
  shown = window;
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
