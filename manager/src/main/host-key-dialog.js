// SPDX-License-Identifier: GPL-3.0-only
// ask the user in a native window before sending credentials to an unfamiliar SSH server
const { InstallError } = require('#nbt/errors');

function question({ action, address, type, fingerprint }) {
  if (action === 'confirm') {
    return {
      type: 'warning', buttons: ['Cancel', 'Trust this key'],
      message: 'Verify the SSH key for ' + address,
      detail: type + '\n' + fingerprint + '\n\n' +
        'Compare this fingerprint with a trusted record from your head unit. ' +
        'If you cannot verify it, cancel. The Manager saves the key here after the system checks pass.',
      checkboxLabel: 'I verified the fingerprint independently', checkboxChecked: false,
    };
  }
  if (!fingerprint) {
    return { type: 'info', buttons: ['OK'], message: 'No saved SSH key for ' + address };
  }
  return {
    type: 'warning', buttons: ['Keep key', 'Forget on this PC'],
    message: 'Saved SSH key for ' + address,
    detail: fingerprint + '\n\n' +
      'Forget this key only after confirming a change of head unit or server key. ' +
      'This clears the local record. The next login will require verification again.',
    checkboxLabel: 'I understand this removes the saved identity check', checkboxChecked: false,
  };
}

async function askHostKey(sender, details, signal) {
  const { BrowserWindow, dialog } = require('electron');
  const parent = BrowserWindow.fromWebContents(sender);
  if (!parent || parent.isDestroyed() || signal?.aborted) throw new InstallError('SSH host key not confirmed.');
  const result = await dialog.showMessageBox(parent, {
    title: 'myNBT Apps Manager', ...question(details), defaultId: 0, cancelId: 0, signal,
  });
  return result.response === 1 && result.checkboxChecked === true && !signal?.aborted && !sender.isDestroyed();
}

// confirm a force-close in a native window, so the full VIN is shown to the owner without passing it to the
// renderer or the log. The default is Cancel and a checkbox must be ticked, as for a host-key change.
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

module.exports = { askHostKey, askForceClose };
