// SPDX-License-Identifier: GPL-3.0-only
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { FILES, LIBRARY, READER } = require('#boost/paths');

function elf(defined = [], undefinedSymbols = []) {
  const names = [Buffer.alloc(1)];
  const symbols = [Buffer.alloc(16)];
  let nameOffset = 1;
  for (const [section, list] of [[1, defined], [0, undefinedSymbols]]) {
    for (const name of list) {
      const symbol = Buffer.alloc(16);
      symbol.writeUInt32LE(nameOffset);
      symbol[12] = 0x12;
      symbol.writeUInt16LE(section, 14);
      symbols.push(symbol);
      names.push(Buffer.from(name + '\0', 'ascii'));
      nameOffset += names.at(-1).length;
    }
  }
  const entries = Buffer.concat(symbols);
  const strings = Buffer.concat(names);
  const header = Buffer.alloc(52);
  Buffer.from([127, 69, 76, 70, 1, 1, 1]).copy(header);
  header.writeUInt16LE(3, 16);
  header.writeUInt16LE(3, 18);
  header.writeUInt32LE(52 + entries.length + strings.length, 32);
  header.writeUInt16LE(40, 46);
  header.writeUInt16LE(3, 48);

  const sections = Buffer.alloc(120);
  sections.writeUInt32LE(11, 44);
  sections.writeUInt32LE(52, 56);
  sections.writeUInt32LE(entries.length, 60);
  sections.writeUInt32LE(2, 64);
  sections.writeUInt32LE(4, 72);
  sections.writeUInt32LE(16, 76);
  sections.writeUInt32LE(3, 84);
  sections.writeUInt32LE(52 + entries.length, 96);
  sections.writeUInt32LE(strings.length, 100);
  sections.writeUInt32LE(1, 112);
  return Buffer.concat([header, entries, strings, sections]);
}

const readerBytes = Buffer.from('#!/bin/sh\necho "reader $*"\nexit 5\n');

async function fakePayload(directory) {
  await fs.mkdir(directory, { recursive: true });
  for (const name of FILES) {
    await fs.writeFile(join(directory, name), Buffer.concat([Buffer.from(name), Buffer.from(Array.from({ length: 256 }, (_, i) => i))]));
  }
  await fs.writeFile(join(directory, READER), readerBytes);
  await fs.writeFile(join(directory, 'nbt_log'), 'the log program');
  await fs.writeFile(join(directory, LIBRARY), elf(['pluginAppInfo'], ['app_export', 'core_export', 'open']));
  await fs.writeFile(join(directory, 'symbols.txt'), 'libAppFramework.A.so app_export\n' +
    'libCoreFramework.A.so core_export\nlibc.so.3 open\n');
}

module.exports = { elf, fakePayload, readerBytes };
