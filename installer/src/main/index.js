// SPDX-License-Identifier: GPL-3.0-only
const { app } = require('electron');
const { join } = require('node:path');
const { registerHandlers } = require('./ipc');
const { openWindow } = require('./window');

app.whenReady().then(() => {
  const root = app.getAppPath();
  const payload = app.isPackaged ? join(process.resourcesPath, 'payload') : join(root, 'build/payload');
  registerHandlers({ root, payload, userData: app.getPath('userData') });
  return openWindow(root).loaded;
}).catch(error => {
  console.error(error.message);
  app.exit(1);
});

app.on('window-all-closed', () => app.quit());
