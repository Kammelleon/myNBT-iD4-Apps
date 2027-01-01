// SPDX-License-Identifier: GPL-3.0-only
// installing, removing and restarting on the simulated car, also cut short; the car keeps a disk only in the container
const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join, resolve } = require('node:path');
const { test: always } = require('node:test');
const { PLUGIN, REQUIRED } = require('#nbt/phone/paths');
const { zip } = require('#nbt/phone/zip');
const { discoverApps } = require('#main/apps');
const { DIRECTORY } = require('#boost/paths');
const { fakePayload } = require('#tools/fake-payload');
const { startSimCar } = require('../tools/sim-car');
const { inContainer } = require('../tools/sim-car/head-unit');
const { openManager } = require('../tools/sim-car/manager');

const PASSWORD = 'sim-only';
const PAGE = 'boost-and-torque';
const PHONE = 'android-auto-and-carplay';
const ROOT = resolve(__dirname, '../..');
const APPS = new Map([...discoverApps(ROOT)].filter(([id]) => [PAGE, PHONE].includes(id)));
const SETTINGS = { settings: { dids: { 12: 'MEVD172' } } };
const test = (name, run) => always(name, { skip: !inContainer() && 'only in the development container' }, run);

function phonePackage(version) {
  const targets = [...REQUIRED.map(name => '{slot}/' + name), '{slot}/nbt_reset',
    PLUGIN + '/libNbtAndroidAuto.so', PLUGIN + '/NbtAndroidAuto.manifest'];
  const files = targets.map((target, index) =>
    ({ target, source: 'file-' + index, mode: '755', data: Buffer.from(version + target) }));
  const listed = files.map(({ data, ...file }) =>
    ({ ...file, sha256: createHash('sha256').update(data).digest('hex') }));
  const manifest = Buffer.from(JSON.stringify({ layout: 'slots', version, files: listed }));
  return zip([['payload/manifest.json', manifest], ...files.map(({ source, data }) => ['payload/' + source, data])],
    new Date(2026, 0, 1));
}

async function start(t, options) {
  const folder = await fs.mkdtemp(join(tmpdir(), 'sim-user-'));
  const payload = join(folder, 'payload');
  await fakePayload(join(payload, PAGE));
  const car = await startSimCar({ gatewayPort: 0, identPort: 0, sshPort: 0, password: PASSWORD,
    restartMs: 50, ...options });
  t.after(async () => {
    await car.close();
    await fs.rm(folder, { recursive: true, force: true });
  });
  const manager = await openManager(car, { userData: join(folder, 'user'), password: PASSWORD, payload, apps: APPS,
    packages: { v1: phonePackage('v1'), v2: phonePackage('v2') } });
  // an install of a page answers with nothing; the window asks for the status next
  const installPage = async () => {
    await manager.operate(PAGE, 'install', SETTINGS);
    return manager.operate(PAGE, 'status');
  };
  return { car, manager, installPage };
}

async function restart(car, manager) {
  await car.restart();
  return manager.reconnect();
}

test('a page is installed, up to date, removed and gone after the restart', async t => {
  const { car, manager, installPage } = await start(t);
  assert.equal((await manager.connect())[PAGE].installed, false);
  const state = await installPage();
  assert.ok(state.installed && state.flags.armed);
  assert.deepEqual(await manager.operate(PAGE, 'check-update'), { current: true });
  assert.equal((await manager.operate(PAGE, 'uninstall')).restartRequired, true);
  await assert.rejects(manager.operate(PAGE, 'install', SETTINGS), /Restart/);
  assert.equal((await restart(car, manager))[PAGE].installed, false);
  assert.equal((await car.shell(`test -e '${DIRECTORY}'`)).code, 1);
});

test('a page copy that is cut short is not armed and the next install finishes it', async t => {
  const { car, manager, installPage } = await start(t);
  await manager.connect();
  car.faults.set('drop-on', 'cat > ');
  car.faults.set('drop-after', 3);
  await assert.rejects(manager.operate(PAGE, 'install', SETTINGS), /Connection lost/);
  await assert.rejects(manager.operate(PAGE, 'status'), /Connect to the head unit first/);
  await manager.connect();
  await assert.rejects(manager.operate(PAGE, 'install', SETTINGS), /Another Manager holds the lock/);
  assert.ok(!(await restart(car, manager))[PAGE].flags?.armed);
  assert.ok((await installPage()).flags.armed);
});

test('a lock left behind stops every change until the restart', async t => {
  const { car, manager, installPage } = await start(t);
  await manager.connect();
  car.faults.set('lock-left');
  for (const operation of ['install', 'uninstall']) {
    await assert.rejects(manager.operate(PAGE, operation, SETTINGS), /Another Manager holds the lock/);
  }
  await assert.rejects(manager.call('restart'), /Another Manager holds the lock/);
  await restart(car, manager);
  assert.ok((await installPage()).installed);
});

test('the phone package goes into both slots, changes slot and is removed', async t => {
  const { car, manager } = await start(t);
  await manager.connect();
  const slots = state => state.slots.map(({ state: content }) => content);
  const first = await manager.operate(PHONE, 'install', { version: 'v1' });
  assert.deepEqual([first.selected, slots(first)[0]], ['a', 'ready']);
  assert.equal((await restart(car, manager))[PHONE].running, 'a');
  assert.deepEqual(slots(await manager.operate(PHONE, 'install', { version: 'v2' })), ['ready', 'ready']);
  assert.equal((await manager.operate(PHONE, 'select-slot', { slot: 'a' })).selected, 'a');
  assert.deepEqual(slots(await manager.operate(PHONE, 'remove-slot', { slot: 'b' })), ['ready', 'empty']);
  assert.equal((await manager.operate(PHONE, 'uninstall')).restartRequired, true);
  assert.equal((await restart(car, manager))[PHONE].installed, false);
});

test('Restart NBT restarts the car through nbt_reset, the session ends and the car comes back', async t => {
  const { car, manager } = await start(t);
  await manager.connect();
  await manager.operate(PHONE, 'install', { version: 'v1' });
  await manager.call('restart');
  await assert.rejects(manager.call('identify'), /Connect to the head unit first/);
  while (car.state.starts === 0) await new Promise(done => setTimeout(done, 20));
  assert.equal((await manager.reconnect())[PHONE].running, 'a');
});

test('only programs of the head unit and paths on its disk are reached', async t => {
  const { car } = await start(t);
  for (const command of ['awk 1', 'head -1 /fs/ram3/x', 'cat /etc/passwd', "cat '/work/package.json'", 'rm -rf /']) {
    assert.equal((await car.shell(command)).code, 127, command);
  }
  assert.equal((await car.shell('cd /fs/ram3 && echo $PWD')).stdout.toString(), '/fs/ram3\n');
});
