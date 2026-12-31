// SPDX-License-Identifier: GPL-3.0-only
// what the handlers need from the system, supplied by Electron
const { ipcMain, net, shell } = require('electron');
const { askForceClose } = require('./force-close-dialog');

function peerOf({ sender, senderFrame }) {
  return {
    trusted: senderFrame === sender.mainFrame,
    window: sender,
    gone: () => sender.isDestroyed(),
    send: (name, data) => sender.send(name, data),
  };
}

function electronHost() {
  return {
    handle: (channel, listener) => ipcMain.handle(channel, (event, args) => listener(args, peerOf(event))),
    fetch: (url, options) => net.fetch(url, options),
    openLink: url => shell.openExternal(url),
    openFolder: folder => shell.openPath(folder),
    confirmForceClose: askForceClose,
  };
}

module.exports = { electronHost };
