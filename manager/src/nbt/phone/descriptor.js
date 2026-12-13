// SPDX-License-Identifier: GPL-3.0-only
// expose the shared phone package to the Apps Manager
const { PhoneRemote } = require('./remote');
const { loadPayload, fileCount } = require('./payload');
const { install } = require('./install');
const { uninstall } = require('./uninstall');
const { status } = require('./status');
const { saveLogs } = require('./logs');

// the phone package carries a version; the head unit keeps the version of its selected slot
async function checkUpdate(nbt, { providers: available }, log) {
  const { version: installed } = await status(nbt, log);
  return { current: installed === available, installed, available };
}

module.exports = {
  payloadFolder: 'phone',
  packageNote: 'CarPlay and Android Auto share one package. Installing or removing either app does the same for both.',
  remote: transport => new PhoneRemote(transport),
  loadPayload,
  fileCount,
  install,
  uninstall,
  status,
  saveLogs,
  checkUpdate,
};
