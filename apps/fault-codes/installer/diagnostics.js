// SPDX-License-Identifier: GPL-3.0-only
// startup status and page log access for the Apps Manager
const fs = require('node:fs/promises');
const { join, posix } = require('node:path');
const { InstallError } = require('#nbt/errors');
const { FLAGS, LOG, managedPath } = require('./paths');

async function status(nbt, log = console.log) {
  const installed = await nbt.directoryExists();
  const flags = {};
  for (const name of FLAGS) {
    flags[name] = installed && await nbt.exists(managedPath(name));
    log(name + ' = ' + (flags[name] ? 'present' : 'absent'));
  }
  const data = await nbt.readLog();
  const lines = data?.toString('utf8').trimEnd().split(/\r?\n/) ?? [];
  log(lines.slice(-20).join('\n') || 'Fault memory page log unavailable.');
  const last = lines.findLast(line => /^(load:|proof:)/.test(line));
  return { installed, flags, proven: flags.armed && !flags.attempt && last === 'proof: attempt removed' };
}

async function saveLogs(nbt, output, log = console.log) {
  const data = await nbt.readLog();
  if (!data) throw new InstallError('Fault memory page log unavailable');
  await fs.mkdir(output, { recursive: true });
  const target = join(output, posix.basename(LOG));
  await fs.writeFile(target, data);
  log('Saved ' + target);
}

module.exports = { status, saveLogs };
