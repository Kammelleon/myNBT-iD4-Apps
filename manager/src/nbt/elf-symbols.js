// SPDX-License-Identifier: GPL-3.0-only
const ELF = Buffer.from([127, 69, 76, 70, 1, 1, 1]);

function dynamicSymbols(data) {
  if (data.length < 52 || !data.subarray(0, 7).equals(ELF)) {
    throw new Error('expected a 32-bit little-endian ELF file');
  }
  if (data.readUInt16LE(16) !== 3 || data.readUInt16LE(18) !== 3) {
    throw new Error('expected an x86 shared object');
  }

  const sectionOffset = data.readUInt32LE(32);
  const sectionSize = data.readUInt16LE(46);
  const sectionCount = data.readUInt16LE(48);
  if (!sectionOffset || sectionSize !== 40 || sectionOffset + sectionCount * 40 > data.length) {
    throw new Error('invalid section headers');
  }
  const sections = Array.from({ length: sectionCount }, (_, index) => {
    const start = sectionOffset + index * 40;
    return {
      type: data.readUInt32LE(start + 4),
      offset: data.readUInt32LE(start + 16),
      size: data.readUInt32LE(start + 20),
      link: data.readUInt32LE(start + 24),
      entrySize: data.readUInt32LE(start + 36),
    };
  });

  const tables = sections.filter(section => section.type === 11);
  if (tables.length !== 1) throw new Error('expected one dynamic symbol table');
  const { offset, size, link, entrySize } = tables[0];
  if (entrySize !== 16 || size % 16 || link >= sectionCount || offset + size > data.length) {
    throw new Error('invalid dynamic symbol table');
  }

  const names = sections[link];
  if (names.type !== 3 || names.offset + names.size > data.length) throw new Error('invalid string table');
  const strings = data.subarray(names.offset, names.offset + names.size);
  const imports = new Set();
  const exports = new Set();
  for (let position = offset; position < offset + size; position += 16) {
    const name = data.readUInt32LE(position);
    const binding = data[position + 12] >> 4;
    if (!name || (binding !== 1 && binding !== 2)) continue;
    const end = strings.indexOf(0, name);
    const visibility = data[position + 13] & 3;
    const section = data.readUInt16LE(position + 14);
    if (end < 0 || section === 0xffff) throw new Error('invalid dynamic symbol entry');
    const bytes = strings.subarray(name, end);
    if (bytes.some(byte => byte > 127)) throw new Error('non-ASCII dynamic symbol name');
    const symbol = bytes.toString('ascii');
    if (section === 0) imports.add(symbol);
    else if (visibility === 0 || visibility === 3) exports.add(symbol);
  }
  return { imports, exports };
}

module.exports = { dynamicSymbols };
