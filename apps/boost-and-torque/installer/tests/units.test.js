// SPDX-License-Identifier: GPL-3.0-only
// the units chosen in the install window are kept on the NBT, and a change made there is read back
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

test('the units chosen at install stay on the NBT and a change made there is what the window shows next', async t => {
  const root = await fs.mkdtemp(join(__dirname, 'head-unit-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const fake = new FakeHeadUnit(join(root, 'car'));
  const nbt = new BoostAndTorqueNbt(fake);
  await fake.seed();
  await fakePayload(join(root, 'payload'));
  const { providers, files } = await app.loadPayload(join(root, 'payload'), true);
  const quiet = () => {};
  const units = fake.path(DIRECTORY + '/units');
  const install = units => app.install(nbt, providers, files, quiet, () => {}, units && { dids: { ...DEFAULTS, units } });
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
