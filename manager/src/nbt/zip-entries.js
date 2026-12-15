// SPDX-License-Identifier: GPL-3.0-only
// unpacks a zip archive completely, so a damaged one is noticed before it reaches the head unit
const { crc32, inflateRawSync } = require('node:zlib');

const LIMIT = 65536;

function entries(data, limit = LIMIT, largest = LIMIT) {
  const end = data.length - 22;
  if (data.length > limit) throw new Error('too large');
  if (end < 0 || data.readUInt32LE(end) !== 0x06054b50) throw new Error('no end record');
  const count = data.readUInt16LE(end + 10);
  let entry = data.readUInt32LE(end + 16);
  const files = new Map();
  let remaining = limit * 3;
  for (let i = 0; i < count; ++i) {
    if (data.readUInt32LE(entry) !== 0x02014b50) throw new Error('damaged directory');
    const method = data.readUInt16LE(entry + 10);
    const packed = data.readUInt32LE(entry + 20);
    const name = data.toString('latin1', entry + 46, entry + 46 + data.readUInt16LE(entry + 28));
    const local = data.readUInt32LE(entry + 42);
    if (data.readUInt32LE(local) !== 0x04034b50 || (method !== 0 && method !== 8)) throw new Error('damaged entry');
    const start = local + 30 + data.readUInt16LE(local + 26) + data.readUInt16LE(local + 28);
    if (start + packed > end) throw new Error('entry past the directory');
    const stored = data.subarray(start, start + packed);
    const contents = method === 8 ? inflateRawSync(stored, { maxOutputLength: largest }) : stored;
    if (contents.length !== data.readUInt32LE(entry + 24) || crc32(contents) !== data.readUInt32LE(entry + 16)) {
      throw new Error('checksum of ' + name);
    }
    remaining -= contents.length;
    if (remaining < 0) throw new Error('expanded archive too large');
    if (files.has(name)) throw new Error('two entries named ' + name);
    files.set(name, contents);
    entry += 46 + data.readUInt16LE(entry + 28) + data.readUInt16LE(entry + 30) + data.readUInt16LE(entry + 32);
  }
  if (entry !== end) throw new Error('directory size');
  return files;
}

module.exports = { entries };
