// SPDX-License-Identifier: GPL-3.0-only
// the gateway is found by asking single addresses, never by a broadcast
const assert = require('node:assert/strict');
const { EventEmitter } = require('node:events');
const { test } = require('node:test');
const { encode, CONTROL } = require('#nbt/enet/frame');
const { startSimCar } = require('../../manager/tools/sim-car');
const { identifyDirect, parseIdentification, sweep } = require('../node/gateway-search');

const VIN = 'WBAXX1234567890AB';

async function start(t, options = {}) {
  const ports = { gatewayPort: 0, identPort: 0, sshPort: 0 };
  const car = await startSimCar({ ...ports, password: 'sim-only', ssh: 'locked', ...options });
  t.after(() => car.close());
  return car;
}

// a socket that notes every send and fails for the hosts in errors
function fakeUdp({ errors = {}, sent = [] } = {}) {
  return () => {
    const socket = new EventEmitter();
    socket.setBroadcast = () => assert.fail('a broadcast needs an entitlement');
    socket.bind = (_options, done) => queueMicrotask(done);
    socket.close = () => {};
    socket.send = (_message, _port, host, done) => {
      sent.push(host);
      queueMicrotask(() => done(errors[host] ? Object.assign(new Error('failed'), { code: errors[host] }) : null));
    };
    return socket;
  };
}

test('identifyDirect finds the simulated gateway', async t => {
  const car = await start(t);
  const reply = await identifyDirect('127.0.0.1', { port: car.identPort });
  assert.deepEqual(reply, { ip: '127.0.0.1', diagadr: '10', vin: VIN });
});

test('identifyDirect gives null when nothing answers', async t => {
  const car = await start(t);
  await car.close();
  assert.equal(await identifyDirect('127.0.0.1', { port: car.identPort, timeout: 200 }), null);
});

test('identifyDirect reports the reason when no request could leave', async () => {
  const create = fakeUdp({ errors: { '169.254.1.1': 'EPERM' } });
  await assert.rejects(identifyDirect('169.254.1.1', { timeout: 50, create }), { code: 'EPERM' });
});

test('replies that are short, of a wrong length or of another control word are null', () => {
  for (const hex of ['', '0000', '000000ff0011', '000000000001']) {
    assert.equal(parseIdentification(Buffer.from(hex, 'hex')), null);
  }
  assert.equal(parseIdentification(encode(CONTROL.identification, Buffer.from('something else'))), null);
});

test('an identification without a VIN is still read', () => {
  const reply = encode(CONTROL.identification, Buffer.from('DIAGADR10BMWMAC001A37AABBCC'));
  assert.deepEqual(parseIdentification(reply), { diagadr: '10', vin: null });
});

test('sweep names the only gateway', async t => {
  const car = await start(t);
  const result = await sweep({ hosts: ['127.0.0.1'], port: car.identPort, settle: 200 });
  assert.equal(result.gateway, '127.0.0.1');
  assert.deepEqual(result.ambiguous, []);
  assert.equal(result.sent, 1);
});

test('two gateways: none is chosen', async t => {
  const first = await start(t);
  await start(t, { host: '127.0.0.2', identPort: first.identPort });
  const result = await sweep({ hosts: ['127.0.0.1', '127.0.0.2'], port: first.identPort, settle: 200 });
  assert.equal(result.gateway, null);
  assert.deepEqual(result.ambiguous, ['127.0.0.1', '127.0.0.2']);
});

test('an answer other than DIAGADR 10 is no gateway', async t => {
  const car = await start(t, { diagadr: '63' });
  const result = await sweep({ hosts: ['127.0.0.1'], port: car.identPort, settle: 200 });
  assert.equal(result.gateway, null);
  assert.deepEqual(result.ambiguous, []);
});

test('sweep counts send errors and goes on', async () => {
  const sent = [];
  const create = fakeUdp({ sent, errors: { '169.254.1.2': 'EHOSTUNREACH' } });
  const result = await sweep({ hosts: ['169.254.1.1', '169.254.1.2', '169.254.1.3'], settle: 10, create });
  assert.deepEqual(sent, ['169.254.1.1', '169.254.1.2', '169.254.1.3']);
  assert.equal(result.sent, 2);
  assert.deepEqual(result.sendErrors, { EHOSTUNREACH: 1 });
});

test('sweep leaves out network and broadcast addresses', async () => {
  const sent = [];
  await sweep({ hosts: ['10.0.0.0', '10.0.0.1', '10.0.0.255'], settle: 10, create: fakeUdp({ sent }) });
  assert.deepEqual(sent, ['10.0.0.1']);
});

test('sweep keeps to its rate', async () => {
  const hosts = Array.from({ length: 100 }, (_, index) => '10.0.0.' + (index + 1));
  const { ms } = await sweep({ hosts, perSecond: 500, settle: 0, create: fakeUdp() });
  assert.ok(ms >= 150 && ms < 600, ms + ' ms');
});

test('sweep stops when it is aborted', async () => {
  const sent = [];
  const hosts = Array.from({ length: 200 }, (_, index) => '10.0.0.' + (index + 1));
  await sweep({ hosts, perSecond: 200, settle: 0, create: fakeUdp({ sent }), signal: AbortSignal.timeout(100) });
  assert.ok(sent.length < 100, sent.length + ' sent');
});
