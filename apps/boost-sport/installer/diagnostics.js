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
  const last = lines.findLast(line => /^(load:|skip:|startup |interrupted session|session close failed)/.test(line));
  const proven = installed && flags.armed && !flags.attempt && !flags.disabled && !flags.active &&
    last === 'startup proven';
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
