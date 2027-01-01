// SPDX-License-Identifier: GPL-3.0-only
// opening and closing SSH on the simulated car with the Manager's own code
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { discoverGateway } = require('#nbt/enet/discovery');
const { startSimCar } = require('../tools/sim-car');
const { HOST, onPortsOf, openManager } = require('../tools/sim-car/manager');

const PASSWORD = 'sim-only';

async function start(t, options) {
  const car = await startSimCar({ gatewayPort: 0, identPort: 0, sshPort: 0, password: PASSWORD,
    restartMs: 50, ...options });
  const userData = await fs.mkdtemp(join(tmpdir(), 'sim-user-'));
  t.after(async () => {
    await car.close();
    await fs.rm(userData, { recursive: true, force: true });
  });
  return { car, userData, manager: await openManager(car, { userData, password: PASSWORD, apps: new Map() }) };
}

test('a locked car is opened, logged in to and closed again', async t => {
  const { car, manager } = await start(t, { ssh: 'locked' });
  const before = await manager.call('ssh-state');
  assert.deepEqual([before.debug, before.port, before.hasSavedRecord], [0, 'refused', false]);
  await assert.rejects(manager.connect(), /No connection/);

  const opened = await manager.call('ssh-unlock');
  assert.match(opened.banner, /^SSH-2\.0-dropbear/);
  assert.deepEqual(await manager.connect(), {});
  await manager.call('disconnect');
  assert.equal((await manager.call('ssh-state')).hasSavedRecord, true);

  assert.equal((await manager.call('ssh-restore')).port, 'refused');
  assert.equal(car.state.open, false);
  assert.equal((await manager.call('ssh-state')).hasSavedRecord, false);
});

test('a car opened by another tool is closed only after the question', async t => {
  const { manager } = await start(t, { ssh: 'open' });
  const { forceClose } = await manager.call('ssh-state');
  assert.equal((await manager.call('ssh-force-close', { id: forceClose })).port, 'refused');
});

test('a wrong key is refused and leaves SSH closed', async t => {
  const { car } = await start(t, { ssh: 'locked' });
  const client = await onPortsOf(car).connectTransport();
  t.after(() => client.close());
  const ask = async text => (await client.request(0x63, Buffer.from(text, 'hex'))).toString('hex');
  await ask('1003');
  await ask('3101fd2effffffff');
  assert.equal(await ask('3101fd2f00000020' + '00'.repeat(128)), '7f3135');
  assert.equal(await ask('3101fdac'), '7f3133');
  assert.equal(car.state.open, false);
});

test('two gateways stop the unlock before any request', async t => {
  const { car, userData } = await start(t, { ssh: 'locked', faults: { 'second-gateway': true } });
  const { unlockSsh } = require('#nbt/enet/index');
  const dgram = require('node:dgram');
  const create = kind => {
    const socket = dgram.createSocket(kind);
    const send = socket.send.bind(socket);
    socket.send = (data, _port, _host, done) => send(data, car.identPort, HOST, done);
    return socket;
  };
  const interfaces = { lo: [{ family: 'IPv4', internal: false, address: HOST, netmask: '255.0.0.0' }] };
  const discover = options => discoverGateway({ ...options, timeout: 300, create, interfaces });
  await assert.rejects(unlockSsh({ stateDir: userData, discover }), /More than one ENET gateway/);
  assert.deepEqual(car.uds, []);
});

test('a silent car is reported as not found', async t => {
  const { car, manager } = await start(t, { faults: { silent: true } });
  await assert.rejects(manager.call('ssh-state'));
  assert.equal(car.uds.length, 1);
});
