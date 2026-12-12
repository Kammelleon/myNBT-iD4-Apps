// SPDX-License-Identifier: GPL-3.0-only
const { app, dialog } = require('electron');
const { join } = require('node:path');
const { registerHandlers } = require('./ipc');
const { openWindow } = require('./window');

// a second copy would write the same files on the head unit at the same time
if (!app.requestSingleInstanceLock()) app.exit(0);

let shown;
app.on('second-instance', () => {
  if (!shown || shown.isDestroyed()) return;
  if (shown.isMinimized()) shown.restore();
  shown.focus();
});

app.whenReady().then(() => {
  const root = app.getAppPath();
  const payload = app.isPackaged ? join(process.resourcesPath, 'payload') : join(root, 'build/payload');
  const handlers = registerHandlers({ root, payload, userData: app.getPath('userData') });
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
