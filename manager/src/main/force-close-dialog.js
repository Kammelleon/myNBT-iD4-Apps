// SPDX-License-Identifier: GPL-3.0-only
// confirm a forced Close SSH in a native window, so the full VIN never reaches the renderer or the log

async function askForceClose(sender, { vin, address }, signal) {
  const { BrowserWindow, dialog } = require('electron');
  const parent = BrowserWindow.fromWebContents(sender);
  if (!parent || parent.isDestroyed() || signal?.aborted) return false;
  const result = await dialog.showMessageBox(parent, {
    title: 'myNBT Apps Manager', type: 'warning', buttons: ['Cancel', 'Close SSH'], defaultId: 0, cancelId: 0, signal,
    message: 'Close SSH on VIN ' + vin + '?',
    detail: 'This PC has no saved original state for this unit (' + address + '). Forcing debug access off ' +
      'may interrupt other sessions and leave you without remote access, and the Manager cannot undo another ' +
      'tool\'s changes. Park with the ignition on, keep the ENET cable connected and finish other diagnostic ' +
      'work first.',
    checkboxLabel: 'I understand this forces SSH off to the standard locked state', checkboxChecked: false,
  });
  return result.response === 1 && result.checkboxChecked === true && !signal?.aborted && !sender.isDestroyed();
}

module.exports = { askForceClose };
