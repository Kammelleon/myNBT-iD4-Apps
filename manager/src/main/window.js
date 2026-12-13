// SPDX-License-Identifier: GPL-3.0-only
const { BrowserWindow } = require('electron');
const { join } = require('node:path');

function openWindow(root, { offscreen = false } = {}) {
  const window = new BrowserWindow({
    title: 'myNBT Apps Manager',
    width: 1040,
    height: 680,
    minWidth: 760,
    minHeight: 550,
    backgroundColor: '#0f1115',
    icon: join(root, 'manager/assets/icon.png'),
    show: !offscreen,
    useContentSize: true,
    autoHideMenuBar: true,
    webPreferences: {
      preload: join(root, 'manager/src/main/preload.js'),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true,
      offscreen,
    },
  });
  window.webContents.setWindowOpenHandler(() => ({ action: 'deny' }));
  window.webContents.on('will-navigate', event => event.preventDefault());
  const loaded = window.loadFile(join(root, 'manager/src/renderer/index.html'));
  return { window, loaded };
}

module.exports = { openWindow };
