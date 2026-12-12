// SPDX-License-Identifier: GPL-3.0-only
// Apps Manager entry point for the Sport page
const { loadPayload } = require('./payload');
const { check } = require('#nbt/page-install');
const { SportRemote } = require('./remote');
const { status, saveLogs } = require('./diagnostics');
const paths = require('./paths');
const { DIRECTORY, MANAGED, MANIFEST, managedPath } = paths;

async function uninstall(nbt, log = console.log) {
  if (await nbt.directoryExists()) {
    await nbt.validateFiles();
    await nbt.remove(MANIFEST);
    for (const name of MANAGED) {
      if (name !== MANIFEST && name !== 'active') await nbt.remove(name);
    }
    if (await nbt.exists(managedPath('active'))) log('Keeping the active marker until reinstall.');
    else await nbt.run("rmdir '" + DIRECTORY + "'");
  }
  log('BoostSport is uninstalled.');
}

module.exports = {
  fileCount: paths.PAYLOAD.length,
  remote: transport => new SportRemote(transport),
  loadPayload,
  install: (nbt, ...args) => nbt.install(...args),
  check, uninstall, status, saveLogs,
};
