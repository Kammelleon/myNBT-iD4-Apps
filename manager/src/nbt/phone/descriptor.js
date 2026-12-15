// SPDX-License-Identifier: GPL-3.0-only
// expose the shared phone package to the Apps Manager
const { PhoneRemote } = require('./remote');
const { loadPackage } = require('./payload');
const { install } = require('./install');
const { uninstall } = require('./uninstall');
const { status } = require('./status');
const { readSlots, selectSlot, removeSlot } = require('./slots');
const { saveLogs } = require('./logs');

module.exports = {
  payloadFolder: 'phone',
  packageNote: 'CarPlay and Android Auto share one package. Installing or removing either app does the same for both.',
  remote: transport => new PhoneRemote(transport),
  loadPackage,
  install,
  uninstall,
  status,
  readSlots,
  selectSlot,
  removeSlot,
  saveLogs,
};
