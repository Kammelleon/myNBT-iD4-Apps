// SPDX-License-Identifier: GPL-3.0-only
// The NBT security-access key: a seed from the head unit becomes the response the gateway expects.
// Algorithm and the embedded NBT key pair are documented in the SSH unlock reference and verified
// byte-for-byte against a real ENET capture; attribution is in the repository NOTICE.
const { createHash } = require('node:crypto');
const { InstallError } = require('../errors');

// 1024-bit NBT key pair (BTLD 00001275). Big-endian, used as integers for m^EXP mod MOD.
const NBT = {
  prefix: Buffer.from('00001275', 'hex'),
  bytes: 128,
  exponent: BigInt('0x' +
    '998856008382ba602b6ca489a9d0778763472ed4924588b9cf551e80642c318e' +
    '25833855b6f428d52056176617cbcfd522767d8acdf3e25c0e1ec51eabcffb31' +
    '029dfae39af27f6f0dc26ada6cc870aa553c08c09d4e5cfc8d41cab301cca28a' +
    'b1a31264e25160071bf038a921ee53599a5bf763dcad2f779809e8db6d2ed8eb'),
  modulus: BigInt('0x' +
    'e64c8100c54417904122f6ce7eb8b34b14eac63edb684d16b6ffadc096424a55' +
    '3844d480926e3d3fb081231923b1b7bfb3b1bc5034edd38a152e27ae01b7f8cb' +
    '698f4b1452c247f6722ebcfa2a893294ae4ff2beb2258e9f97ba70b23f472447' +
    'fec8233c76494f75dff577a3112f02d5a64bf7a08e9d1e1e4087f880cd835173'),
};

function modpow(base, exponent, modulus) {
  let result = 1n;
  base %= modulus;
  while (exponent > 0n) {
    if (exponent & 1n) result = (result * base) % modulus;
    exponent >>= 1n;
    base = (base * base) % modulus;
  }
  return result;
}

function toBigIntLE(buffer) {
  let value = 0n;
  for (let i = buffer.length - 1; i >= 0; i -= 1) value = (value << 8n) | BigInt(buffer[i]);
  return value;
}

function toBufferBE(value, length) {
  const out = Buffer.alloc(length);
  for (let i = length - 1; i >= 0; i -= 1) {
    out[i] = Number(value & 0xffn);
    value >>= 8n;
  }
  if (value !== 0n) throw new InstallError('Security response did not fit the expected key length.');
  return out;
}

// seed (8 bytes from 71 01 FD 2E) -> the 128-byte key for 31 01 FD 2F
function calculateKey(seed) {
  if (!Buffer.isBuffer(seed) || seed.length !== 8) {
    throw new InstallError('The head unit challenge must contain exactly eight seed bytes.');
  }
  const message = Buffer.concat([Buffer.from('ffffffff', 'hex'), NBT.prefix, seed]);
  const digest = createHash('md5').update(message).digest();
  const number = toBigIntLE(digest);
  const result = toBufferBE(modpow(number, NBT.exponent, NBT.modulus), NBT.bytes);
  // the gateway reads the result as 32-bit words in reverse order; bytes within each word stay put
  const words = [];
  for (let i = NBT.bytes - 4; i >= 0; i -= 4) words.push(result.subarray(i, i + 4));
  return Buffer.concat(words);
}

module.exports = { calculateKey, NBT };
