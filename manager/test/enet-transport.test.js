// SPDX-License-Identifier: GPL-3.0-only
// the ENET session skips acks and echoes, waits through a response-pending, and treats a lost link apart
const assert = require('node:assert/strict');
const { EventEmitter } = require('node:events');
const net = require('node:net');
const { test } = require('node:test');
const { sshState, unlockSsh, restoreSsh } = require('#nbt/enet/index');
const { connect, LinkError, PENDING_LIMIT } = require('#nbt/enet/transport');
const { encode, Reader, CONTROL } = require('#nbt/enet/frame');

function fakeSocket() {
  const socket = new EventEmitter();
  socket.written = [];
  socket.write = buffer => { socket.written.push(Buffer.from(buffer)); return true; };
  socket.destroy = () => socket.emit('destroyed');
  queueMicrotask(() => socket.emit('connect'));
  return socket;
}

// the UDS of the last frame the session wrote (after src/tgt)
function lastRequest(socket) {
  const reader = new Reader();
  reader.push(socket.written.at(-1));
  return reader.next().body.subarray(2);
}

const reply = (control, body) => encode(control, Buffer.from(body, 'hex'));

test('the diagnostic connector receives the selected local address', async () => {
  const localAddress = '169.254.65.171';
  const client = await connect('169.254.7.118', {
    localAddress,
    connect(options) {
      assert.deepEqual(options, { host: '169.254.7.118', port: 6801, localAddress });
      return fakeSocket();
    },
  });
  client.close();
});

test('an unreachable gateway points to the Local Network permission on macOS only', async () => {
  const failure = (platform, code) => {
    const socket = new EventEmitter();
    queueMicrotask(() => socket.emit('error', Object.assign(new Error('connect ' + code), { code })));
    return connect('169.254.7.118', { platform, connect: () => socket }).catch(error => error.message);
  };
  const usual = code => 'No ENET connection to 169.254.7.118:6801 (connect ' + code + ').';
  assert.equal(await failure('darwin', 'EHOSTUNREACH'),
    'macOS may block the connection to 169.254.7.118:6801 (connect EHOSTUNREACH).');
  assert.equal(await failure('darwin', 'ECONNREFUSED'), usual('ECONNREFUSED'));
  assert.equal(await failure('win32', 'EHOSTUNREACH'), usual('EHOSTUNREACH'));
  assert.equal(await failure('linux', 'EHOSTUNREACH'), usual('EHOSTUNREACH'));
});

test('state, unlock and restore bind the diagnostic socket to the adapter that heard the gateway', async t => {
  t.mock.method(net, 'connect', () => assert.fail('unexpected network connection'));
  const ip = '169.254.7.118';
  const localAddress = '169.254.65.171';
  const stop = new Error('stop at socket creation');
  for (const operation of [sshState, unlockSsh, restoreSsh]) {
    await assert.rejects(operation({
      discover: async () => ({ ip, localAddress }),
      statePath: 'C:/state/original.json',
      loadState: async () => ({ schema: 'nbt-ssh-state-v1', created_utc: '2026-12-21T00:00:00.000Z',
        vin: 'WBAXX1234567890AB', identity: ['HWEL_00000001_10_11_12'], gateway: ip, hu_ip: '169.254.199.99',
        debug_initial: 0, ssh_tcp_initial: 'refused', phase: 'opened' }),
      socketConnect(options) {
        assert.deepEqual(options, { host: ip, port: 6801, localAddress });
        throw stop;
      },
    }), error => error === stop);
  }
});

test('a positive reply is returned after acks and echoes are skipped', async () => {
  const socket = fakeSocket();
  const client = await connect('x', { connect: () => socket });
  const pending = client.request(0x63, [0x22, 0xf1, 0x01]);
  assert.equal(lastRequest(socket).toString('hex'), '22f101');
  socket.emit('data', reply(CONTROL.ack, 'f46322f101'));        // gateway ack: ignored
  socket.emit('data', reply(CONTROL.diagnostic, '63f422f101')); // echo of the request: ignored
  socket.emit('data', reply(CONTROL.diagnostic, '63f462f10100001275'));
  assert.equal((await pending).toString('hex'), '62f10100001275');
});

test('a response-pending extends the wait past the original deadline', async () => {
  const socket = fakeSocket();
  const client = await connect('x', { connect: () => socket });
  const pending = client.request(0x63, [0x10, 0x03], { p2: 100 });
  const wait = ms => new Promise(done => setTimeout(done, ms));
  socket.emit('data', reply(CONTROL.diagnostic, '63f47f1078'));  // 7F 10 78: response pending
  await wait(60);
  socket.emit('data', reply(CONTROL.diagnostic, '63f47f1078'));  // another pending keeps the ECU alive
  await wait(60);                                                // now past the original 100 ms deadline
  socket.emit('data', reply(CONTROL.diagnostic, '63f45003'));
  assert.equal((await pending).toString('hex'), '5003');
});

test('a late reply buffered while idle cannot satisfy a repeated request', async () => {
  const socket = fakeSocket();
  const client = await connect('x', { connect: () => socket });
  const request = () => client.request(0x63, [0x22, 0xf1, 0x01], { p2: 20 });
  await assert.rejects(request(), /No answer from ECU/);
  socket.emit('data', reply(CONTROL.diagnostic, '63f462f10100001275'));
  const next = request();
  socket.emit('data', reply(CONTROL.ack, 'f46322f101'));
  await assert.rejects(next, /No answer from ECU/);
});

test('pending replies cannot extend the hard deadline even when a positive reply follows immediately', async t => {
  let now = 0;
  t.mock.method(Date, 'now', () => now);
  const pending = reply(CONTROL.diagnostic, '63f47f1078');
  const positive = reply(CONTROL.diagnostic, '63f45003');
  for (const late of [Buffer.concat([pending, positive]), positive]) {
    const socket = fakeSocket();
    const client = await connect('x', { connect: () => socket });
    const result = client.request(0x63, [0x10, 0x03], { p2: 6000 });
    const deadline = now + PENDING_LIMIT;
    for (now += 5000; now < deadline; now += 5000) socket.emit('data', pending);
    now = deadline + 1;
    socket.emit('data', late);
    await assert.rejects(result, /No answer from ECU/);
  }
});

test('a closed link rejects as a link loss, not a silent ECU', async () => {
  const socket = fakeSocket();
  const client = await connect('x', { connect: () => socket });
  const pending = client.request(0x63, [0x22, 0xf1, 0x01]);
  socket.emit('close');
  await assert.rejects(pending, error => error instanceof LinkError);
});

test('a gateway HSFZ error word fails the request at once, not by timeout', async () => {
  const socket = fakeSocket();
  const client = await connect('x', { connect: () => socket });
  const pending = client.request(0x63, [0x22, 0xf1, 0x01], { p2: 60000 });
  socket.emit('data', reply(0x0040, 'deadbeef'));   // gateway error control word, not a diagnostic reply
  await assert.rejects(pending, /Gateway HSFZ error 0x0040/);
});

test('a request that never answers times out against its deadline', async () => {
  const socket = fakeSocket();
  const client = await connect('x', { connect: () => socket });
  await assert.rejects(client.request(0x63, [0x22, 0xf1, 0x01], { p2: 40 }), /No answer from ECU/);
});

test('a link lost between requests is reported as a loss, not as a silent ECU', async () => {
  const socket = fakeSocket();
  const client = await connect('x', { connect: () => socket });
  socket.emit('close');  // the link drops while no request is in flight
  await assert.rejects(client.request(0x63, [0x22, 0xf1, 0x01], { p2: 40 }), error => error instanceof LinkError);
});

test('a timed-out request does not leak the payload (the security key) into its message', async () => {
  const socket = fakeSocket();
  const client = await connect('x', { connect: () => socket });
  const key = 'ab'.repeat(128);
  const pending = client.request(0x63, Buffer.from('3101fd2f00000020' + key, 'hex'), { p2: 40 });
  await assert.rejects(pending, error => {
    assert.ok(/31 01 FD 2F/.test(error.message), 'names the routine');
    assert.ok(!error.message.includes('abab'), 'does not include the key bytes');
    return true;
  });
});
