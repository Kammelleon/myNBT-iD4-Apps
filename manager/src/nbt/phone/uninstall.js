// SPDX-License-Identifier: GPL-3.0-only
// stop the phone service and remove the shared package
const { setTimeout: delay } = require('node:timers/promises');
const { InstallError } = require('#nbt/errors');
const { HMI, RT, PLUGIN, SLOT_LINK, SLOT_INFO, SLOT_LOADED } = require('./paths');
const { packageStatus } = require('./status');

async function uninstall(nbt, log = console.log, wait = delay) {
  if ((await nbt.read(`test -d '${HMI}'`)).code !== 0) throw new InstallError('HMI data directory not found.');
  const options = { check: false };
  await nbt.run(`test -d '${RT}' && touch '${RT}/disabled'`, options);
  log('  stopping the Android Auto service');
  await nbt.run('slay -f -Q -s TERM native_service', options);
  await nbt.run('slay -f -Q -s TERM nbt_cluster', options);
  await wait(3000);
  await nbt.run(`rm -f '${SLOT_LINK}' '${SLOT_INFO}' '${SLOT_LOADED}'`, options);
  for (const directory of [PLUGIN, RT]) {
    await nbt.run(`rm -r '${directory}'`, options);
    const still = (await nbt.read(`test -e '${directory}'`)).code === 0;
    log(`  ${still ? 'NOT removed' : 'removed'} ${directory}`);
    if (still) throw new InstallError('Could not remove ' + directory);
  }
  log('Removed. Everything is gone after the next iDrive restart.');
  return packageStatus(false, null, 'a', null);
}

module.exports = { uninstall };
