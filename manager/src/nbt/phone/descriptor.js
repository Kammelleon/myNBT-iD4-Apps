// SPDX-License-Identifier: GPL-3.0-only
// expose the shared phone package to the Apps Manager
const { PhoneRemote } = require('./remote');
const { loadPayload, fileCount } = require('./payload');
const { install } = require('./install');
const { uninstall } = require('./uninstall');
const { status } = require('./status');
const { saveLogs } = require('./logs');

const { filesMatch } = require('./files');
const { RT, PLUGIN } = require('./paths');

async function checkUpdate(nbt, { providers: available, files }, log) {
  const { version: installed, flags, selected } = await status(nbt, log);
  const entries = files.filter(({ target }) => target.startsWith('{slot}/') || target.startsWith(PLUGIN + '/'))
    .map(entry => ({ ...entry, path: entry.target.replace('{slot}', RT + '/slot-' + selected) }));
  const current = installed === available && flags.armed && !flags.rejected && await filesMatch(nbt, entries);
  return { current, installed, available };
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
