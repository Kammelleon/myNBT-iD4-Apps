// SPDX-License-Identifier: GPL-3.0-only
// the units and the style chosen in the install window are kept on the NBT and read back
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { BoostAndTorqueNbt } = require('#boost/remote');
const { DIRECTORY } = require('#boost/paths');
const { DEFAULTS } = require('#boost/dids');
const app = require('#boost/descriptor');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { fakePayload } = require('#tools/fake-payload');

async function headUnit(t) {
  const root = await fs.mkdtemp(join(__dirname, 'head-unit-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const fake = new FakeHeadUnit(join(root, 'car'));
  await fake.seed();
  await fakePayload(join(root, 'payload'));
  const { providers, files } = await app.loadPayload(join(root, 'payload'), true);
  const nbt = new BoostAndTorqueNbt(fake);
  return { fake, nbt, install: settings => app.install(nbt, providers, files, quiet, () => {}, settings) };
}

const quiet = () => {};

test('the units chosen at install stay on the NBT and a change made there is what the window shows next', async t => {
  const { fake, nbt, install: installWith } = await headUnit(t);
  const units = fake.path(DIRECTORY + '/units');
  const install = units => installWith(units && { dids: { ...DEFAULTS, units } });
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

test('the chosen style is read back, and an install that names none keeps the one on the NBT', async t => {
  const { fake, nbt, install } = await headUnit(t);
  const style = async () => (await app.status(nbt, quiet)).style;
  await install({ style: 'bars' });
  assert.equal(await style(), 'bars');
  await install({ style: 'dials' });
  assert.equal(await style(), 'dials');
  await fs.writeFile(fake.path(DIRECTORY + '/style'), 'bars\n');
  await install();
  assert.equal(await style(), 'bars');
  await assert.rejects(install({ style: '../x' }), /Unknown style/);
  await install({ style: 'bars' });
  await app.uninstall(nbt, quiet);
  await assert.rejects(fs.stat(fake.path(DIRECTORY)), { code: 'ENOENT' });
});
