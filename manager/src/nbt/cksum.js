// SPDX-License-Identifier: GPL-3.0-only
const table = Uint32Array.from({ length: 256 }, (_, index) => {
  let crc = index << 24;
  for (let bit = 0; bit < 8; bit += 1) {
    crc = (crc << 1) ^ (crc < 0 ? 0x04c11db7 : 0);
  }
  return crc;
});

function posixCksum(data) {
  let crc = 0;
  for (const byte of data) crc = (crc << 8) ^ table[(crc >>> 24) ^ byte];
  for (let size = data.length; size; size = Math.floor(size / 256)) {
    crc = (crc << 8) ^ table[(crc >>> 24) ^ (size & 255)];
  }
  return ~crc >>> 0;
}

module.exports = { posixCksum };
