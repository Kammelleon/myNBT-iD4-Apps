// SPDX-License-Identifier: GPL-3.0-only
// startup state and independent page, reader and renderer logs
const fs = require('node:fs/promises');
const { join, posix } = require('node:path');
const { InstallError } = require('#nbt/errors');
const { FLAGS, LOGS, MANIFEST, managedPath } = require('./paths');

async function status(nbt, log = console.log) {
  const present = await nbt.directoryExists();
  const installed = present && await nbt.exists(managedPath(MANIFEST), '-f');
  const flags = {};
  for (const name of FLAGS) {
    flags[name] = present && await nbt.exists(managedPath(name));
    log(name + ' = ' + (flags[name] ? 'present' : 'absent'));
  }
  const data = await nbt.readLog();
  const lines = data?.toString('utf8').trimEnd().split(/\r?\n/) ?? [];
  log(lines.slice(-20).join('\n') || 'BoostSport page log unavailable.');
  // as on the head unit, a display proof outweighs the attempt left next to it by a power cut
  const interrupted = flags.active && !flags.displayed;
  const proven = installed && flags.armed && flags.proven && !flags.disabled && !interrupted;
  return { installed, flags, proven };
}

async function saveLogs(nbt, output, log = console.log) {
  let saved = 0;
  for (const path of LOGS) {
    const data = await nbt.readLog(path);
    if (data === null) continue;
    if (!saved) await fs.mkdir(output, { recursive: true });
    const target = join(output, posix.basename(path));
    await fs.writeFile(target, data);
    log('Saved ' + target);
    ++saved;
  }
  if (!saved) throw new InstallError('BoostSport logs unavailable');
}

module.exports = { status, saveLogs };
