// SPDX-License-Identifier: GPL-3.0-only
// the security-access key reproduces the verified NBT capture exactly
const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');
const { test } = require('node:test');
const { calculateKey } = require('#nbt/enet/seed-key');

// from a real NBT ENET capture (SSH unlock reference, section 8)
const SEED = Buffer.from('7e06b80cdb55937b', 'hex');
const KEY = (
  '79ef7b6a926fbcd427e1a0014bfc37214ed46e686d305543305bf64ca7a33d2f' +
  '54021886566e29b7c3b2380d65e48b00c6f74437ff83fd3efef2dbe4e069055f' +
  'de070013a145c4f4fab309872626cb45279deee942b770292d4d83459c398901' +
  '535f2eccd5d45ae9524bf3b3b3ef862830e4bdca58bcf9d47986edbaa5eca82c'
);

test('the MD5 of the challenge block matches the captured digest', () => {
  const message = Buffer.from('ffffffff000012757e06b80cdb55937b', 'hex');
  assert.equal(createHash('md5').update(message).digest('hex'), 'f3633e4320ca1420bc779c99f7b64b55');
});

test('the seed produces the captured 128-byte key', () => {
  const key = calculateKey(SEED);
  assert.equal(key.length, 128);
  assert.equal(key.toString('hex'), KEY);
});

test('a wrong seed does not produce the captured key', () => {
  const other = Buffer.from('7e06b80cdb55937c', 'hex');
  assert.notEqual(calculateKey(other).toString('hex'), KEY);
});

test('the seed must be exactly eight bytes', () => {
  assert.throws(() => calculateKey(Buffer.alloc(7)), /eight seed bytes/);
  assert.throws(() => calculateKey(Buffer.alloc(9)), /eight seed bytes/);
  assert.throws(() => calculateKey('7e06b80cdb55937b'), /eight seed bytes/);
});
