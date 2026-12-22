// SPDX-License-Identifier: GPL-3.0-only
// the units and the style chosen in the install window are kept on the NBT and read back
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { BoostAndTorqueNbt } = require('#boost/remote');
const { DIRECTORY } = require('#boost/paths');
const app = require('#boost/descriptor');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { boostPayload } = require('./payload');

async function headUnit(t, style = 'basic') {
  const root = await fs.mkdtemp(join(__dirname, 'head-unit-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const fake = new FakeHeadUnit(join(root, 'car'));
  await fake.seed();
  await boostPayload(join(root, 'payload'), style);
  const pack = await app.loadPayload(join(root, 'payload'), true);
  assert.equal(pack.style, style);
  const { providers, files } = pack;
  const nbt = new BoostAndTorqueNbt(fake);
  return { fake, nbt, install: settings => app.install(nbt, providers, files, quiet, () => {}, settings) };
}

const quiet = () => {};
const N55 = { ecu: '12', live: '4205', liveScale: '0.078125', ambient: '4201', ambientScale: '0.0390625' };

test('the units chosen at install stay on the NBT and a change made there is what the window shows next', async t => {
  const { fake, nbt, install: installWith } = await headUnit(t);
  const units = fake.path(DIRECTORY + '/units');
  const install = units => installWith(units ? { dids: { ...N55, units } } : { dids: N55 });
  assert.deepEqual(app.settingsFields.map(field => field.key).slice(-1), ['units']);
  await install('imperial');
  assert.equal(await fs.readFile(units, 'latin1'), 'imperial\n');
  assert.equal((await app.status(nbt, quiet)).dids.units, 'imperial');
  await fs.writeFile(units, 'metric\n');
  assert.equal((await app.status(nbt, quiet)).dids.units, 'metric');
  await install();
  assert.equal(await fs.readFile(units, 'latin1'), 'metric\n');
  await assert.rejects(install('furlongs'), /Unknown units/);
  await app.uninstall(nbt, quiet);
  await assert.rejects(fs.stat(units), { code: 'ENOENT' });
});

for (const { id } of require('../../app.json').styles) {
  test('install and read back ' + id, async t => {
    const { fake, nbt, install } = await headUnit(t, id);
    await install({ style: id, dids: N55 });
    assert.equal((await app.status(nbt, quiet)).style, id);
    await assert.rejects(install({ style: '../x', dids: N55 }), /Unknown style/);
    await app.uninstall(nbt, quiet);
    await assert.rejects(fs.stat(fake.path(DIRECTORY)), { code: 'ENOENT' });
  });
}
