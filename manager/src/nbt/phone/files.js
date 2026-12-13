// SPDX-License-Identifier: GPL-3.0-only
// compare and install the slot files and loader pair
const { posix } = require('node:path');
const { posixCksum } = require('#nbt/cksum');
const { RT, PLUGIN, quote } = require('./paths');

async function installedSums(nbt, targets) {
  const { stdout } = await nbt.read('cksum ' + targets.map(quote).join(' ') + ' 2>/dev/null');
  const sums = new Map();
  for (const line of stdout.toString().split(/\r\n|[\n\r\v\f\x1c-\x1e\x85\u2028\u2029]/)) {
    const parts = /^\s*(\d+)\s+(\d+)\s+(\S.*)$/.exec(line);
    if (parts) sums.set(parts[3], [Number(parts[1]), Number(parts[2])]);
  }
  return sums;
}

async function listing(nbt, folder) {
  const { stdout } = await nbt.read('ls ' + quote(folder));
  return stdout.toString().split(/[\p{White_Space}\x1c-\x1f]+/u)
    .filter(name => name && name !== '.' && name !== '..' && !name.includes('/'));
}

function matches(sums, { path, data }) {
  const sum = sums.get(path);
  return sum?.[1] === data.length && sum[0] === posixCksum(data);
}

function describeFile(log, action, name, size) {
  log('  ' + action.padEnd(6) + name.padEnd(46) + ' ' + String(size).padStart(8) + ' bytes');
}

async function writeFiles(nbt, log, entries, force, onFile) {
  const sums = force ? new Map() : await installedSums(nbt, entries.map(entry => entry.path));
  let skipped = 0;
  for (const entry of entries) {
    const { data, mode, path } = entry;
    const name = posix.basename(path);
    if (matches(sums, entry)) {
      await nbt.run(`chmod ${mode} ${quote(path)}`);
      describeFile(log, 'same', name, data.length);
      skipped += 1;
    } else {
      describeFile(log, 'write', name, data.length);
      await nbt.put(data, path, mode);
    }
    onFile();
  }
  return skipped;
}

async function installPluginFolder(nbt, log, entries, force, onFile) {
  const names = entries.map(entry => posix.basename(entry.path)).sort();
  const present = (await listing(nbt, PLUGIN)).sort();
  const sums = force ? new Map() : await installedSums(nbt, entries.map(entry => entry.path));
  if (present.length === names.length && names.every((name, index) => name === present[index]) &&
      entries.every(entry => matches(sums, entry))) {
    for (const name of names) {
      log('  same  ' + name.padEnd(46));
      onFile();
    }
    return;
  }
  const staging = RT + '/plugin.new';
  const next = quote(staging);
  const old = quote(RT + '/plugin.old');
  const folder = quote(PLUGIN);
  await nbt.run(`rm -rf ${next} ${old} && mkdir -p ${next}`);
  for (const { path, data, mode } of entries) {
    const name = posix.basename(path);
    describeFile(log, 'write', name, data.length);
    await nbt.put(data, staging + '/' + name, mode);
    onFile();
  }
  // keep both renames in one command across a dropped connection
  await nbt.run(`(test ! -d ${folder} || mv ${folder} ${old}) && mv ${next} ${folder} && rm -rf ${old}`);
  log('  ' + PLUGIN + ': the loader and the manifest swapped in');
}

async function filesMatch(nbt, entries) {
  const sums = await installedSums(nbt, entries.map(entry => entry.path));
  return entries.every(entry => matches(sums, entry));
}

module.exports = { filesMatch, listing, writeFiles, installPluginFolder };
