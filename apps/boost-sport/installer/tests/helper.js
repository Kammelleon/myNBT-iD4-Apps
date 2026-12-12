// SPDX-License-Identifier: GPL-3.0-only
// minimal in-memory ELF fixtures for the Sport package checks
const base = 0x8048000;

function segment(data, index, type, start, size, flags) {
  const values = [type, start, base + start, base + start, size, size, flags, 1];
  values.forEach((value, i) => data.writeUInt32LE(value, 52 + index * 32 + i * 4));
}

function helper(name) {
  const data = Buffer.alloc(632);
  const panel = name === 'sport_panel';
  const libraries = panel ? ['libc.so.3', 'libz.so.2'] : ['libc.so.3', 'libcpp.so.4', 'libm.so.2'];
  Buffer.from([0x7f, 69, 76, 70, 1, 1, 1]).copy(data);
  data.writeUInt16LE(2, 16);
  data.writeUInt16LE(3, 18);
  data.writeUInt32LE(1, 20);
  data.writeUInt32LE(base + 400, 24);
  data.writeUInt32LE(52, 28);
  data.writeUInt32LE(512, 32);
  [52, 32, 3, 40, 3, 0].forEach((value, i) => data.writeUInt16LE(value, 40 + i * 2));
  segment(data, 0, 1, 0, 512, 5);
  segment(data, 1, 3, 160, data.write('/usr/lib/ldqnx.so.2\0', 160), 4);
  segment(data, 2, 2, 200, 48, 4);
  let length = 1;
  for (const [i, library] of libraries.entries()) {
    data.writeUInt32LE(1, 200 + i * 8);
    data.writeUInt32LE(length, 204 + i * 8);
    length += data.write(library + '\0', 260 + length);
  }
  const symbols = panel ? ['compress2', 'uncompress', 'crc32'] : ['dlsym', 'clock_gettime', 'fcntl'];
  for (const [i, symbol] of symbols.entries()) {
    const position = 416 + (i + 1) * 16;
    data.writeUInt32LE(length, position);
    data[position + 12] = 0x12;
    length += data.write(symbol + '\0', 260 + length);
  }
  data.writeUInt32LE(11, 552 + 4);
  data.writeUInt32LE(416, 552 + 16);
  data.writeUInt32LE(64, 552 + 20);
  data.writeUInt32LE(2, 552 + 24);
  data.writeUInt32LE(16, 552 + 36);
  data.writeUInt32LE(3, 592 + 4);
  data.writeUInt32LE(260, 592 + 16);
  data.writeUInt32LE(length, 592 + 20);
  const end = 200 + libraries.length * 8;
  [5, base + 260, 10, length].forEach((value, i) => data.writeUInt32LE(value, end + i * 4));
  data.write(panel ? 'boost-sport-input\0boost-sport-frame\0' : 'boost-sport-want\0boost-sport-did\0', 350);
  return data;
}

module.exports = { helper };
