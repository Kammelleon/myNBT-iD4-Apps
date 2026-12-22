// SPDX-License-Identifier: GPL-3.0-only
// gateway discovery broadcasts on every adapter and keeps only the ZGW (DIAGADR 10)
const assert = require('node:assert/strict');
const { EventEmitter } = require('node:events');
const { test } = require('node:test');
const { discoverGateway, adapters, broadcastOf } = require('#nbt/enet/discovery');
const { sshState } = require('#nbt/enet/index');
const { encode, CONTROL } = require('#nbt/enet/frame');

const enet = { lo: [{ family: 'IPv4', internal: true, address: '127.0.0.1', netmask: '255.0.0.0' }],
  eth: [{ family: 'IPv4', internal: false, address: '169.254.65.171', netmask: '255.255.0.0' }] };
const identReply = diagadr =>
  encode(CONTROL.identification, Buffer.from('DIAGADR' + diagadr + 'BMWMAC001A37AABBCCBMWVINWBAXX1234567890AB', 'latin1'));

// a dgram double that replies from the given peers as soon as a broadcast is sent
function fakeUdp(peers, sendError = null) {
  return () => {
    const socket = new EventEmitter();
    socket.setBroadcast = () => {};
    socket.close = () => {};
    socket.bind = (_opts, cb) => cb && cb();
    socket.send = (_message, _port, _to, done) => {
      queueMicrotask(() => done(sendError));
      for (const [address, diagadr] of peers) {
        queueMicrotask(() => socket.emit('message', identReply(diagadr), { address }));
      }
    };
    return socket;
  };
}

test('only the loopback is dropped; a link-local adapter is used', () => {
  const found = adapters(enet);
  assert.deepEqual(found, [{ address: '169.254.65.171', broadcast: '169.254.255.255' }]);
  assert.equal(broadcastOf('192.168.1.10', '255.255.255.0'), '192.168.1.255');
});

test('the gateway that answers DIAGADR 10 is selected, with the adapter that heard it', async () => {
  const result = await discoverGateway({
    interfaces: enet, create: fakeUdp([['169.254.7.118', '10'], ['169.254.199.99', '63']]), timeout: 200,
  });
  assert.deepEqual(result, { ip: '169.254.7.118', localAddress: '169.254.65.171' });
});

test('discovery refuses to choose between two gateways', async () => {
  const result = await discoverGateway({
    interfaces: enet, create: fakeUdp([['169.254.7.119', '10'], ['169.254.7.118', '10']]), timeout: 20,
  });
  assert.equal(result.ip, null);
  assert.deepEqual(result.ambiguous, ['169.254.7.118', '169.254.7.119']);
  await assert.rejects(sshState({
    discover: async () => result, connectTransport: () => assert.fail('unexpected connection'),
  }), /More than one ENET gateway/);
});

test('a reply whose declared length contradicts the datagram is not accepted', async () => {
  const create = () => {
    const socket = new EventEmitter();
    socket.setBroadcast = () => {};
    socket.close = () => {};
    socket.bind = (_opts, cb) => cb && cb();
    socket.send = (_m, _p, _to, done) => {
      queueMicrotask(() => done(null));
      const bad = identReply('10');
      bad.writeUInt32BE(bad.length, 0);   // declares six bytes too many for this datagram
      queueMicrotask(() => socket.emit('message', bad, { address: '169.254.7.118' }));
    };
    return socket;
  };
  const result = await discoverGateway({ interfaces: enet, create, timeout: 50 });
  assert.equal(result.ip, null);        // the malformed gateway reply was ignored, not selected
  assert.equal(result.reached, true);   // the broadcast still went out
});

test('the same gateway address on two adapters is ambiguous', async () => {
  const interfaces = { ...enet, other: [{ ...enet.eth[0], address: '169.254.65.172' }] };
  const result = await discoverGateway({ interfaces, create: fakeUdp([['169.254.7.118', '10']]), timeout: 20 });
  assert.equal(result.ip, null);
  assert.deepEqual(result.ambiguous, ['169.254.7.118 via 169.254.65.171', '169.254.7.118 via 169.254.65.172']);
});

test('failed send callbacks report the adapter error without claiming network access', async () => {
  const create = fakeUdp([], new Error('network unreachable'));
  const result = await discoverGateway({ interfaces: enet, create, timeout: 20 });
  assert.equal(result.reached, false);
  assert.equal(result.errors.length, 2);
  for (const error of result.errors) assert.match(error, /169\.254\.65\.171 .*network unreachable/);
});

test('with no DIAGADR 10 answer the result has no gateway but says it reached the network', async () => {
  const result = await discoverGateway({
    interfaces: enet, create: fakeUdp([['169.254.199.99', '63']]), timeout: 150,
  });
  assert.equal(result.ip, null);
  assert.deepEqual(result.answered, ['169.254.199.99']);
  assert.equal(result.reached, true);
  assert.deepEqual(result.errors, []);
});

test('an adapter that cannot broadcast is surfaced, not swallowed', async () => {
  const broken = () => {
    const socket = new EventEmitter();
    socket.setBroadcast = () => {};
    socket.close = () => {};
    socket.bind = (_opts, cb) => { socket.emit('error', new Error('bind failed')); cb && cb(); };
    socket.send = () => { throw new Error('network is down'); };
    return socket;
  };
  const result = await discoverGateway({ interfaces: enet, create: broken, timeout: 120 });
  assert.equal(result.ip, null);
  assert.equal(result.reached, false);
  assert.ok(result.errors.some(e => /network is down|bind failed/.test(e)));
});
