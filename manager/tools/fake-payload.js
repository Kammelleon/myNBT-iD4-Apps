// SPDX-License-Identifier: GPL-3.0-only
// test ELF files and a standalone Boost and Torque payload
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { zip } = require('./fake-sport');
const { MANIFEST, LIBRARY, READER } = require('#boost/paths');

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

// what tells the styles of Boost and Torque apart: their pictures and a few lines of the page
const looks = {
  basic: { ranges: [[55000, 55040], [55100, 55140]], models: '<raDataModel id="32"/><imageIdModel id="33" imageId="55000"/>' +
    '<imageIdModel id="35" imageId="55100"/>', image: '<image id="100" model="31">' },
  bars: { ranges: [[55000, 55007], [55010, 55137], [55140, 55187]], models: '<imageIdModel id="33" imageId="55010"/>',
    image: '<image id="131" model="31">' },
};

async function fakePayload(directory, style = 'basic') {
  const { ranges, models, image } = looks[style];
  await fs.mkdir(directory, { recursive: true });
  const images = {};
  for (const [first, last] of ranges) {
    for (let id = first; id <= last; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  }
  await fs.writeFile(join(directory, 'BoostAndTorque_ALL_Images.zip'), zip(images));
  await fs.writeFile(join(directory, 'BoostAndTorque_ALL_Texts.zip'), zip({ 'de.txt': '100000=de\n1=Boost\n' }));
  await fs.copyFile(join(__dirname, '../../apps/boost-and-torque/page', MANIFEST), join(directory, MANIFEST));
  await fs.writeFile(join(directory, 'BoostAndTorque.xml'), '<pluginApps><pluginApp text="Boost">' +
    '<imageIdModel id="31" imageId="55000"/>' + models +
    '<hmiState text="Boost and Torque">' + image + '</image></hmiState></pluginApp></pluginApps>');
  await fs.writeFile(join(directory, READER), readerBytes);
  await fs.writeFile(join(directory, 'nbt_log'), 'the log program');
  await fs.writeFile(join(directory, LIBRARY), Buffer.concat([
    elf(['pluginAppInfo'], ['app_export', 'core_export', 'open']),
    Buffer.from('BoostAndTorque\0boost-and-torque-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0'),
  ]));
  await fs.writeFile(join(directory, 'symbols.txt'), 'libAppFramework.A.so app_export\n' +
    'libCoreFramework.A.so core_export\nlibc.so.3 open\n');
}

module.exports = { elf, fakePayload, readerBytes };
