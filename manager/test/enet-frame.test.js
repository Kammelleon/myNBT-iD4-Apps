// SPDX-License-Identifier: GPL-3.0-only
// HSFZ framing: length counts source + target + UDS, and only whole frames are handed back
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { request, encode, Reader, CONTROL } = require('#nbt/enet/frame');

test('a diagnostic request matches the captured frame layout', () => {
  // 22 F1 01 from tester F4 to NBT 63: length = 5 (F4, 63, 22, F1, 01)
  assert.equal(request(0xf4, 0x63, [0x22, 0xf1, 0x01]).toString('hex'), '0000000500' + '01' + 'f46322f101');
});

test('the reader returns one whole frame at a time and keeps the remainder', () => {
  const reader = new Reader();
  const seed = request(0x63, 0xf4, Buffer.from('7101fd2e7e06b80cdb55937b', 'hex'));
  reader.push(seed.subarray(0, 4));
  assert.equal(reader.next(), null);                 // header incomplete
  reader.push(seed.subarray(4));
  const frame = reader.next();
  assert.equal(frame.control, CONTROL.diagnostic);
  assert.equal(frame.body.toString('hex'), '63f47101fd2e7e06b80cdb55937b');
  assert.equal(reader.next(), null);
});

test('two concatenated frames are read in order', () => {
  const reader = new Reader();
  reader.push(Buffer.concat([
    encode(CONTROL.ack, Buffer.from([0xf4, 0x63])),
    encode(CONTROL.diagnostic, Buffer.from('63f47101fdac', 'hex')),
  ]));
  assert.equal(reader.next().control, CONTROL.ack);
  assert.equal(reader.next().body.toString('hex'), '63f47101fdac');
  assert.equal(reader.next(), null);
});

test('an oversized frame length is rejected', () => {
  const reader = new Reader();
  reader.push(Buffer.concat([Buffer.from('00020000', 'hex'), Buffer.alloc(4)]));
  assert.throws(() => reader.next(), /Invalid HSFZ frame/);
});
