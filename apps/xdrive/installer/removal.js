// SPDX-License-Identifier: GPL-3.0-only
// keeps the app on the head unit while xDrive is off, because its page is what switches it on again
const { InstallError } = require('#nbt/errors');
const paths = require('./paths');

// an SSH command does not inherit the boot environment
const LIBRARIES = 'LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib ';
const SWITCH = 'nbt_xdrive';
// DSC DBE1, by its place in reader/files.cpp
const CHANNEL = 3;
const CHANNELS = 5;
const COMMAND = `${LIBRARIES}'${paths.managedPath(paths.READER)}' --once ${1 << CHANNEL}`;
const LOCKED = 7;
const NO_INPUT = { stdin: Buffer.alloc(0), timeout: 30, check: false, maxOutput: 4096 };

// "S3 <refused> <time> <raw> ..." with one pair per channel: on, off, refused or null
function parseFunction(text) {
  const parts = text.trim().split(/\s+/);
  if (parts[0] !== 'S3' || parts.length !== 2 + 2 * CHANNELS || !parts.slice(1).every(part => /^\d+$/.test(part))) return null;
  if (Number(parts[1]) & (1 << CHANNEL)) return 'refused';
  if (parts[2 + 2 * CHANNEL] === '0') return null;
  return { 0: 'off', 1: 'on' }[parts[3 + 2 * CHANNEL]] ?? null;
}

// connections on which the state could not be read once: the next Uninstall goes ahead
const unread = new WeakSet();

async function beforeRemoval(nbt, log) {
  // without its switching program the app never switched anything off
  if (!await nbt.exists(paths.managedPath(SWITCH), '-f') || !await nbt.exists(paths.managedPath(paths.READER), '-f')) return;
  log('Reading whether xDrive is on ...');
  const { code, stdout, stderr } = await nbt.transport.execute(COMMAND, NO_INPUT);
  for (const line of stderr?.toString('latin1').split('\n').filter(Boolean).slice(-20) ?? []) log('nbt_sport: ' + line.trim());
  const state = code === 0 ? parseFunction(stdout.toString('latin1')) : null;
  // a DSC that does not know the function was never told to turn it off
  if (state === 'on' || state === 'refused') return log(state === 'on' ? 'xDrive is on.' : 'This car has no such function.');
  if (state === 'off') {
    throw new InstallError('xDrive is off. Switch it on in Vehicle information > xDrive, then uninstall. Nothing was removed.');
  }
  if (code === LOCKED) {
    throw new InstallError('xDrive not read: a page is reading the car right now. Close it in iDrive and uninstall again.');
  }
  if (unread.has(nbt.transport)) return log('The state of xDrive is still unknown. Uninstalling as asked.');
  unread.add(nbt.transport);
  throw new InstallError('xDrive not read: the car gave no answer. Turn the ignition on and uninstall again. ' +
    'The next Uninstall removes the app even without an answer.');
}

module.exports = { COMMAND, beforeRemoval, parseFunction };
