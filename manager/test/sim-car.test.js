// SPDX-License-Identifier: GPL-3.0-only
// the Manager's own code against the simulated car
const assert = require('node:assert/strict');
const dgram = require('node:dgram');
const { once } = require('node:events');
const net = require('node:net');
const { test } = require('node:test');
const { setTimeout: delay } = require('node:timers/promises');
const { checkAccess } = require('#nbt/access');
const { encode, CONTROL } = require('#nbt/enet/frame');
const { tcpState } = require('#nbt/enet/probe');
const { connect } = require('#nbt/enet/transport');
const { identify, readDebugState, readHuIp, readVin } = require('#nbt/enet/unlock');
const { connect: sshConnect } = require('#nbt/ssh');
const { startSimCar } = require('../tools/sim-car');

const HOST = '127.0.0.1';
const PASSWORD = 'sim-only';

async function start(t, options = {}) {
  const car = await startSimCar({ gatewayPort: 0, identPort: 0, sshPort: 0, password: PASSWORD, ...options });
  t.after(() => car.close());
  return car;
}

async function diagnose(t, car) {
  const client = await connect(HOST, { connect: () => net.connect({ host: HOST, port: car.gatewayPort }) });
  t.after(() => client.close());
  return client;
}

async function login(t, car, { password = PASSWORD, onDisconnect } = {}) {
  const session = await sshConnect({ host: HOST, port: car.sshPort, password }, () => {}, onDisconnect);
  t.after(() => session.close());
  return session;
}

test('the Manager reads the unit through the simulated gateway', async t => {
  const client = await diagnose(t, await start(t));
  assert.equal(await readVin(client), 'WBAXX1234567890AB');
  assert.equal(await readHuIp(client), '169.254.199.99');
  assert.equal(await readDebugState(client), 1);
  assert.equal((await identify(client)).length, 2);
});

test('the reported address of the head unit follows huIp', async t => {
  const client = await diagnose(t, await start(t, { huIp: '169.254.12.34' }));
  assert.equal(await readHuIp(client), '169.254.12.34');
});

test('opening without the right key is refused and recorded', async t => {
  const car = await start(t);
  const client = await diagnose(t, car);
  assert.equal((await client.request(0x63, [0x31, 0x01, 0xfd, 0xac])).toString('hex'), '7f3133');
  assert.deepEqual(car.uds, ['3101fdac']);
});

test('a direct identification request is answered', async t => {
  const car = await start(t);
  const socket = dgram.createSocket('udp4');
  t.after(() => socket.close());
  socket.send(encode(CONTROL.identification, Buffer.alloc(0)), car.identPort, HOST);
  const [reply] = await once(socket, 'message', { signal: AbortSignal.timeout(2000) });
  assert.equal(reply.readUInt32BE(0), reply.length - 6);
  assert.match(reply.subarray(6).toString('latin1'), /^DIAGADR10BMWMAC[0-9A-F]{12}BMWVINWBAXX1234567890AB$/);
});

test('checkAccess passes over the algorithms of the head unit', async t => {
  const session = await login(t, await start(t));
  assert.deepEqual(await checkAccess(session), { system: 'QNX 6.5.0 x86pc', hmi: true });
});

test('a wrong password is refused', async t => {
  const car = await start(t);
  await assert.rejects(login(t, car, { password: 'other' }), { message: 'Login failed: wrong user or password.' });
});

test('the car does not start without a password', async () => {
  await assert.rejects(startSimCar({ gatewayPort: 0, identPort: 0, sshPort: 0 }), /password/);
});

test('any other SSH command exits with 127 and is recorded', async t => {
  const car = await start(t);
  const session = await login(t, car);
  const result = await session.execute('rm -rf /tmp/x', { timeout: 2, check: false });
  assert.equal(result.code, 127);
  assert.deepEqual(car.commands, ['rm -rf /tmp/x']);
});

test('locked: the SSH port refuses connections and debug is off', async t => {
  const car = await start(t, { ssh: 'locked' });
  assert.equal(await tcpState(HOST, { port: car.sshPort }), 'refused');
  assert.equal(await readDebugState(await diagnose(t, car)), 0);
});

test('freezeSessions: a command gets no answer and no close', async t => {
  const car = await start(t);
  let closed = false;
  const session = await login(t, car, { onDisconnect: () => { closed = true; } });
  car.freezeSessions();
  let answered = false;
  session.execute('uname -s', { timeout: 1, check: false }).catch(() => {}).then(() => { answered = true; });
  await delay(1000);
  assert.equal(answered, false);
  assert.equal(closed, false);
});

test('dropSessions ends a login without a goodbye', async t => {
  const car = await start(t);
  const gone = Promise.withResolvers();
  await login(t, car, { onDisconnect: gone.resolve });
  assert.equal(car.sessions(), 1);
  car.dropSessions();
  const late = new AbortController();
  const ended = await Promise.race([gone.promise.then(() => true), delay(2000, false, { signal: late.signal })]);
  late.abort();
  assert.equal(ended, true);
});

test('closing twice is no error', async t => {
  const car = await start(t);
  await car.close();
  await car.close();
});

test('a slow head unit takes its time for every file it receives, and only for these',
  { skip: !require('../tools/sim-car/head-unit').inContainer() && 'only in the development container' }, async t => {
  const session = await login(t, await start(t, { faults: { slow: '0.3' } }));
  const took = async command => {
    const started = performance.now();
    await session.execute(command, { stdin: Buffer.from('x'), timeout: 5, check: true });
    return performance.now() - started;
  };
  assert.ok(await took('uname -s') < 250);
  assert.ok(await took("cat > '/fs/ram3/slow'") >= 295);
});
