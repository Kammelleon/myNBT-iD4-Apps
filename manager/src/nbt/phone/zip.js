// SPDX-License-Identifier: GPL-3.0-only
// encode diagnostic archives with deflated file entries
const { crc32, deflateRawSync } = require('node:zlib');

function dosTimestamp(date) {
  const time = (date.getHours() << 11) | (date.getMinutes() << 5) | (date.getSeconds() >> 1);
  const day = ((date.getFullYear() - 1980) << 9) | ((date.getMonth() + 1) << 5) | date.getDate();
  return { time, day };
}

function entryHeaders(name, data, offset, { time, day }) {
  const filename = Buffer.from(name);
  const compressed = deflateRawSync(data);
  const local = Buffer.alloc(30);
  local.writeUInt32LE(0x04034b50, 0);
  local.writeUInt16LE(20, 4);
  local.writeUInt16LE(0x800, 6);
  local.writeUInt16LE(8, 8);
  local.writeUInt16LE(time, 10);
  local.writeUInt16LE(day, 12);
  local.writeUInt32LE(crc32(data), 14);
  local.writeUInt32LE(compressed.length, 18);
  local.writeUInt32LE(data.length, 22);
  local.writeUInt16LE(filename.length, 26);

  const central = Buffer.alloc(46);
  central.writeUInt32LE(0x02014b50, 0);
  central.writeUInt16LE(0x314, 4);
  local.copy(central, 6, 4);
  central.writeUInt32LE(0o600 << 16, 38);
  central.writeUInt32LE(offset, 42);
  return { file: [local, filename, compressed], directory: [central, filename] };
}

function zip(entries, now) {
  const files = [];
  const directory = [];
  const stamp = dosTimestamp(now);
  let offset = 0;
  let size = 0;
  for (const [name, data] of entries) {
    const entry = entryHeaders(name, data, offset, stamp);
    files.push(...entry.file);
    directory.push(...entry.directory);
    offset += entry.file.reduce((total, part) => total + part.length, 0);
    size += entry.directory.reduce((total, part) => total + part.length, 0);
  }
  const end = Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50, 0);
  end.writeUInt16LE(entries.length, 8);
  end.writeUInt16LE(entries.length, 10);
  end.writeUInt32LE(size, 12);
  end.writeUInt32LE(offset, 16);
  return Buffer.concat([...files, ...directory, end]);
}

module.exports = { zip };
