// SPDX-License-Identifier: GPL-3.0-only
// the chosen car's file, against real QNX commands
const assert = require('node:assert/strict');
const { after, before, test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { framework } = require('../tools/qnx/framework');
const { openManager, ROOT } = require('../tools/qnx/window');

const IDS = ['fault-codes', 'xdrive'];
const apps = discoverApps(ROOT);
let manager;

before(async () => {
  manager = await openManager('car-setting');
  await framework(manager, ROOT, IDS);
});
after(() => manager?.stop());

for (const id of IDS) {
  const app = apps.get(id);
  test(app.name + ': the chosen car is written, read back and kept', async () => {
    const file = app.remote({}).paths.managedPath('car');
    await manager.connect();
    await manager.operate(id, 'install');
    assert.equal((await manager.operate(id, 'status')).dids.car, 'f10');
    await manager.operate(id, 'install', { settings: { dids: { car: 'f15' } } });
    assert.equal(await manager.shell(`cat '${file}'`), 'f15\n');
    assert.equal((await manager.operate(id, 'status')).dids.car, 'f15');
    assert.deepEqual(await manager.operate(id, 'check-update'), { current: true });
    await manager.operate(id, 'install');
    assert.equal(await manager.shell(`cat '${file}'`), 'f15\n');
  });
}
