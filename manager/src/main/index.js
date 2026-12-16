// SPDX-License-Identifier: GPL-3.0-only
const { app, dialog, net } = require('electron');
const { join } = require('node:path');
const { registerHandlers } = require('./ipc');
const { REPLACES } = require('./manager-swap');
const { ManagerUpdater } = require('./updater');
const { openWindow } = require('./window');

// a second copy would write the same files on the head unit at the same time
if (!app.requestSingleInstanceLock()) app.exit(0);

let shown;
app.on('second-instance', () => {
  if (!shown || shown.isDestroyed()) return;
  if (shown.isMinimized()) shown.restore();
  shown.focus();
});

// only the portable exe can replace itself; a copy run from source or unpacked has no updates
function updater() {
  const { [REPLACES]: replaced, PORTABLE_EXECUTABLE_FILE: own } = process.env;
  if (!app.isPackaged || !own) return null;
  return new ManagerUpdater({ version: app.getVersion(), exe: replaced || own, replaces: Boolean(replaced),
    folder: join(app.getPath('userData'), 'update'), fetch: (url, options) => net.fetch(url, options),
    instance: { release: () => app.releaseSingleInstanceLock(), take: () => app.requestSingleInstanceLock() } });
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
