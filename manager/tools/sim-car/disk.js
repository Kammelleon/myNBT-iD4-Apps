// SPDX-License-Identifier: GPL-3.0-only
// the disk of the simulated head unit: its folders, the car's libraries by name, and only the programs it has
const fs = require('node:fs/promises');
const { dirname, join } = require('node:path');
const { elf } = require('../fake-payload');

const COMMANDS = join(__dirname, '../qnx/commands.txt');
const LIBRARIES = ['libAppFramework.A.so', 'libCoreFramework.A.so'];
const FILES = ['/opt/mm/bin/NmeCmdLine', '/opt/mm/lib/cinemo/cinemo_classes.xml',
  '/opt/sys/lib/libsys_dsi_colibry.so.3',
  '/dev/DisplayManager:0'];
const UNAME = '#!/bin/sh\ncase "$1" in -m) echo x86pc;; -r) echo 6.5.0;; *) echo QNX;; esac\n';

async function put(root, path, data, mode = 0o644) {
  const file = join(root, path);
  await fs.mkdir(dirname(file), { recursive: true });
  await fs.writeFile(file, data, { mode });
}

async function programs(root) {
  const listed = (await fs.readFile(COMMANDS, 'utf8')).split('\n').filter(line => line && !line.startsWith('#'));
  await fs.mkdir(join(root, 'bin'), { recursive: true });
  for (const name of listed.join(' ').split(/\s+/).filter(name => name && name !== 'uname')) {
    const from = await fs.realpath(join('/usr/bin', name)).catch(() => null);
    if (from) await fs.symlink(from, join(root, 'bin', name));
  }
  await put(root, 'bin/uname', UNAME, 0o755);
}

// the car's libraries export what the pages of this payload import
async function libraries(root, payload) {
  const found = new Map(LIBRARIES.map(name => [name, new Set([name.includes('App') ? 'app_export' : 'core_export'])]));
  for (const id of payload ? await fs.readdir(payload).catch(() => []) : []) {
    const text = await fs.readFile(join(payload, id, 'symbols.txt'), 'utf8').catch(() => '');
    for (const line of text.split(/\r?\n/)) {
      const [name, symbol] = line.split(' ');
      found.get(name)?.add(symbol);
    }
  }
  for (const [name, symbols] of found) await put(root, '/opt/hmi/lib/' + name, elf([...symbols]));
}

async function seed({ root, payload, folders }) {
  for (const folder of folders) await fs.mkdir(join(root, folder), { recursive: true });
  for (const file of FILES) await put(root, file, 'x', 0o755);
  await programs(root);
  await libraries(root, payload);
}

module.exports = { seed };
