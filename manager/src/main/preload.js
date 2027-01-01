// SPDX-License-Identifier: GPL-3.0-only
const { contextBridge, ipcRenderer } = require('electron');

async function invoke(channel, args) {
  const result = await ipcRenderer.invoke('installer:' + channel, args);
  if (result.error) throw new Error(result.error);
  return result.value;
}

function listen(channel, callback) {
  ipcRenderer.on('installer:' + channel, (_event, data) => callback(data));
}

contextBridge.exposeInMainWorld('installer', {
  initialize: () => invoke('initialize'),
  connect: options => invoke('connect', options),
  checkAccess: options => invoke('check-access', options),
  disconnect: () => invoke('disconnect'),
  restart: () => invoke('restart'),
  identify: () => invoke('identify'),
  option: choice => invoke('option', choice),
  sshState: options => invoke('ssh-state', options),
  unlockSsh: options => invoke('ssh-unlock', options),
  restoreSsh: options => invoke('ssh-restore', options),
  forceCloseSsh: options => invoke('ssh-force-close', options),
  adapters: () => invoke('adapters'),
  openLink: url => invoke('open-link', url),
  search: options => invoke('search', options),
  searchWifi: options => invoke('search-wifi', options),
  cancelSearch: () => invoke('search-cancel'),
  onSearchProgress: callback => listen('search-progress', callback),
  consent: checks => invoke('consent', checks),
  operate: options => invoke('operate', options),
  wifi: () => invoke('wifi'),
  downloadLogs: () => invoke('download-logs'),
  openLogs: () => invoke('open-logs'),
  releases: options => invoke('releases', options),
  download: options => invoke('download', options),
  checkUpdate: () => invoke('update-check'),
  downloadUpdate: () => invoke('update-download'),
  restartForUpdate: () => invoke('update-restart'),
  onUpdateProgress: callback => listen('update-progress', callback),
  onLog: callback => listen('log', callback),
  onProgress: callback => listen('progress', callback),
  onDisconnect: callback => listen('disconnected', callback),
});
