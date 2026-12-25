// SPDX-License-Identifier: GPL-3.0-only
// finish a deferred removal after restart
const { HMI, RT, PLUGIN, UPDATE } = require('./paths');
const { packageStatus } = require('./status');

async function uninstall(nbt, log = console.log) {
  await nbt.run(`test -d '${HMI}'`);
  for (const directory of [PLUGIN, RT, UPDATE]) {
    await nbt.run(`rm -rf '${directory}' && test ! -e '${directory}'`);
    log('  removed ' + directory);
  }
  return packageStatus(false, null, 'a', null);
}

module.exports = { uninstall };
