// SPDX-License-Identifier: GPL-3.0-only
// the UDS open sequence: identity is guarded, each routine is checked, and the response frame
// matches the verified capture byte-for-byte
const assert = require('node:assert/strict');
const { test } = require('node:test');
const {
  parseSvk, identify, readHuIp, readVin, readDebugState, openSsh, closeSsh, label,
} = require('#nbt/enet/unlock');

const SEED = '7e06b80cdb55937b';
const KEY =
  '79ef7b6a926fbcd427e1a0014bfc37214ed46e686d305543305bf64ca7a33d2f' +
  '54021886566e29b7c3b2380d65e48b00c6f74437ff83fd3efef2dbe4e069055f' +
  'de070013a145c4f4fab309872626cb45279deee942b770292d4d83459c398901' +
  '535f2eccd5d45ae9524bf3b3b3ef862830e4bdca58bcf9d47986edbaa5eca82c';

// a minimal valid F101 identification: a HWEL record and the NBT BTLD 00001275
const svk = btld => Buffer.from(
  '62f101' + '00000002000000' + '01000000010a0b0c' + ('06' + btld + '030d01'), 'hex');
const NBT_SVK = svk('00001275');

// a client scripted with [requestHex, replyBuffer] steps, asserting the exact request order
function scripted(steps) {
  let i = 0;
  const sent = [];
  return {
    sent,
    async request(target, uds) {
      const hex = Buffer.from(uds).toString('hex');
      sent.push(hex);
      assert.ok(i < steps.length, 'unexpected extra request ' + hex);
      const [expect, reply] = steps[i++];
      assert.equal(hex, expect, 'request ' + i);
      if (reply instanceof Error) throw reply;
      return Buffer.from(reply);
    },
  };
}

test('identification accepts the original NBT and rejects anything else', () => {
  const entries = parseSvk(NBT_SVK);
  assert.deepEqual(entries.map(label), ['HWEL_00000001_10_11_12', 'BTLD_00001275_3_13_1']);
  assert.throws(() => parseSvk(svk('00001ffd')), /only the original NBT/i);
  assert.throws(() => parseSvk(Buffer.from('62f190', 'hex')), /not DID F101/i);
});

test('the head-unit IP and VIN are decoded, and a bad VIN is refused', async () => {
  const client = scripted([
    ['22172a', Buffer.from('62172a00a9fec763', 'hex')],
    ['22f190', Buffer.from('62f190' + Buffer.from('WBAXX1234567890AB').toString('hex'), 'hex')],
    ['22f190', Buffer.from('62f190' + Buffer.from('not-a-vin').toString('hex'), 'hex')],
  ]);
  assert.equal(await readHuIp(client), '169.254.199.99');
  assert.equal(await readVin(client), 'WBAXX1234567890AB');
  await assert.rejects(readVin(client), /VIN/);
});

test('the head-unit IP cannot be unspecified, loopback, multicast or broadcast', async () => {
  for (const ip of ['0.0.0.0', '127.0.0.1', '224.0.0.1', '255.255.255.255']) {
    const response = Buffer.from([0x62, 0x17, 0x2a, 0, ...ip.split('.').map(Number)]);
    await assert.rejects(readHuIp(scripted([['22172a', response]])), /non-routable IP/, ip);
  }
});

test('the head-unit IP cannot equal any address on this PC', async () => {
  const reply = Buffer.from('62172a00a9fec763', 'hex');                                 // reports 169.254.199.99
  // a second local address on the PC, not just the selected adapter, is still rejected
  await assert.rejects(readHuIp(scripted([['22172a', reply]]), ['169.254.65.171', '169.254.199.99']), /own address/);
  assert.equal(await readHuIp(scripted([['22172a', reply]]), ['169.254.65.171']), '169.254.199.99');
});

test('a valid-looking VIN from an unrelated response is refused', async () => {
  // 62 F1 50 (wrong DID) carrying 17 legal VIN characters must not be accepted as the VIN
  const client = scripted([
    ['22f190', Buffer.from('62f150' + Buffer.from('WBAXX1234567890AB').toString('hex'), 'hex')],
  ]);
  await assert.rejects(readVin(client), /not DID F190/);
});

test('the debug state decodes off, on and undefined', async () => {
  const state = byte => scripted([['3103a0b0', Buffer.from('7103a0b0' + byte, 'hex')]]);
  assert.equal(await readDebugState(state('00')), 0);
  assert.equal(await readDebugState(state('01')), 1);
  assert.equal(await readDebugState(state('ff')), 0xff);
  await assert.rejects(readDebugState(scripted([['3103a0b0', Buffer.from('7103a0b0', 'hex')]])), /debug-state/);
});

test('the open sequence sends the verified FD2F frame and confirms each routine', async () => {
  const client = scripted([
    ['22f101', NBT_SVK],
    ['22f101', NBT_SVK],
    ['1003', Buffer.from('5003', 'hex')],
    ['3101fd2effffffff', Buffer.from('7101fd2e' + SEED, 'hex')],
    ['3101fd2f00000020' + KEY, Buffer.from('7101fd2f', 'hex')],
    ['3101fdac', Buffer.from('7101fdac', 'hex')],
  ]);
  await openSsh(client, parseSvk(NBT_SVK));
  assert.equal(client.sent.length, 6);
});

test('a changed identity stops the unlock before any security request', async () => {
  const client = scripted([['22f101', svk('00001275')]]);
  // expected identity has a different HWEL serial than the unit now reports
  const expected = parseSvk(Buffer.from(
    '62f101' + '00000002000000' + '01000000990a0b0c' + '0600001275030d01', 'hex'));
  await assert.rejects(openSsh(client, expected), /identity changed/i);
  assert.deepEqual(client.sent, ['22f101']);
});

test('a routine that does not confirm is never read as success', async () => {
  const client = scripted([
    ['22f101', NBT_SVK], ['22f101', NBT_SVK], ['1003', Buffer.from('5003', 'hex')],
    ['3101fd2effffffff', Buffer.from('7101fd2e' + SEED, 'hex')],
    ['3101fd2f00000020' + KEY, Buffer.from('7f3135', 'hex')],  // 7F 31 35: invalid key
  ]);
  await assert.rejects(openSsh(client, parseSvk(NBT_SVK)), /did not confirm/i);
});

test('closing restores the service through routine A0B0', async () => {
  const client = scripted([
    ['1003', Buffer.from('5003', 'hex')],
    ['3101a0b0', Buffer.from('7101a0b0', 'hex')],
  ]);
  await closeSsh(client);
  assert.deepEqual(client.sent, ['1003', '3101a0b0']);
});
