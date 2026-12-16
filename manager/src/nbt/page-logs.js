// SPDX-License-Identifier: GPL-3.0-only
// an app's logs on the head unit: in memory since its last start, and its last sessions on the hard disk
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { InstallError } = require('./errors');

// the program that every app brings along to write its log
const LOGGER = 'nbt_log';
const SESSIONS = [1, 2, 3, 4, 5];
const PARTS = ['', '-mid', '-end'];
const GAP = Buffer.from('--- lines may be missing here, the next ones are later ---\n');

function logPaths(name) {
  const page = '/fs/ram3/' + name + '-page.log';
  const DISK = '/mnt/share/nbt-logs-' + name;
  const sessions = SESSIONS.map(number => PARTS.map(part => 'session-' + number + part + '.log'));
  return { DISK, LOG: page, MEMORY: [page + '.old', page], READER: '/fs/ram3/' + name + '-reader.log', name, sessions };
}

function logCommands({ DISK, MEMORY, READER, sessions }) {
  const files = [...MEMORY, READER, ...sessions.flat().map(file => DISK + '/' + file)];
  return ["ls '" + DISK + "'", "rm -rf '" + DISK + "'", ...files.map(file => "cat '" + file + "'")];
}

async function read(nbt, path) {
  const { code, stdout } = await nbt.run("cat '" + path + "'", { check: false });
  return code === 0 ? stdout : Buffer.alloc(0);
}

// newest first, so that a file renamed in between comes twice and not never
async function readAll(nbt, paths) {
  const parts = [];
  for (const path of paths.toReversed()) parts.unshift(await read(nbt, path));
  return parts;
}

// Trip and Fuel up to 1.2.0 wrote the odometer into its log
const withoutOdometer = data => Buffer.from(data.toString('latin1').replace(/("odometer":\s*)[\d.]+/g, '$1x'), 'latin1');

async function saveLogs(nbt, output, log = console.log) {
  const { DISK, MEMORY, READER, name, sessions } = nbt.paths.LOGS;
  let saved = 0;
  const save = async (file, parts) => {
    const data = withoutOdometer(Buffer.concat(parts));
    if (!data.length) return;
    await fs.mkdir(output, { recursive: true });
    const target = join(output, name + file);
    await fs.writeFile(target, data);
    log('Saved ' + target);
    ++saved;
  };
  await save('-page.log', await readAll(nbt, MEMORY));
  await save('-reader.log', [await read(nbt, READER)]);
  const { code, stdout } = await nbt.run("ls '" + DISK + "'", { check: false });
  const there = code === 0 ? stdout.toString('latin1').split(/\r?\n/) : [];
  // session 1 is the latest one
  for (const [index, files] of sessions.entries()) {
    const found = files.filter(file => there.includes(file));
    const parts = await readAll(nbt, found.map(file => DISK + '/' + file));
    const middle = found.findIndex(file => file.includes('-mid'));
    if (middle > 0) parts.splice(middle, 0, GAP);
    await save('-session-' + (index + 1) + '.log', parts);
  }
  if (!saved) throw new InstallError(nbt.paths.NAME + ' logs unavailable');
}

// the last step of an uninstall; a disk that cannot be written to does not keep the app installed
function removeLogs(nbt) {
  return nbt.run("rm -rf '" + nbt.paths.LOGS.DISK + "'", { check: false });
}

module.exports = { LOGGER, logCommands, logPaths, removeLogs, saveLogs };
