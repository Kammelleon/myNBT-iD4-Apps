// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the Trip Cost package using the Apps Manager filesystem transport
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { elf } = require('#tools/fake-payload');
const { helper, logger, zip } = require('#tools/fake-sport');
const app = require('../descriptor');
const { DIRECTORY, LIBRARY, LOGS, MANIFEST, PAYLOAD, managedPath } = require('../paths');
const { stage } = require('../stage');
const quiet = () => {};
const DISTANCE = '/fs/ram3/trip-cost-distance\0';
const IMAGES = 'TripCost_ALL_Images.zip';
const TEXTS = 'TripCost_ALL_Texts.zip';
const XML = 'TripCost.xml';

async function setup(t) {
  const root = await fs.mkdtemp(join(tmpdir(), 'trip-cost-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  const images = {};
  for (let id = 55000; id <= 55183; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  const written = {
    [XML]: '<pluginApps><pluginApp text="Trip Cost"><imageIdModel id="31" imageId="55000"/>' +
      '<imageIdModel id="42" imageId="55093"/><image id="131" model="31"></image></pluginApp></pluginApps>',
    [TEXTS]: zip({ 'de.txt': '100000=de\n1=Trip Cost\n2=Trip Cost\n' }),
    [IMAGES]: zip(images),
    nbt_log: logger(),
    nbt_trip: helper('', DISTANCE),
    [LIBRARY]: Buffer.concat([elf(['pluginAppInfo'], ['app_export', 'core_export']),
      Buffer.from('TripCost\0/fs/ram3/trip-cost-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]),
    'symbols.txt': 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n',
  };
  for (const [name, data] of Object.entries(written)) await fs.writeFile(join(root, name), data);
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  const target = join(root, 'staged');
  await stage(root, target);
  const { providers, files } = await app.loadPayload(target, true);
  const remote = app.remote(unit);
  const install = settings => app.install(remote, providers, files, quiet, undefined, settings);
  return { directory: unit.path(DIRECTORY), unit, remote, install, files };
}

test('seven files in its own folder, and an uninstall that leaves nothing', async t => {
  const { directory, unit, install, files, remote } = await setup(t);
  assert.equal(app.fileCount, 7);
  assert.equal(DIRECTORY, '/var/opt/hmi/data/rw/Plugins/TripCost');
  await install({ dids: { price: '145', tank: '57', units: 'metric' } });
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed', 'price', 'tank', 'units'].sort());
  for (const name of PAYLOAD) assert.deepEqual(await fs.readFile(join(directory, name)), files[name]);
  for (const name of ['nbt_log', 'nbt_trip']) {
    assert.ok(unit.sent.some(command => command.startsWith("chmod 0755 '" + managedPath(name) + ".tmp'")));
  }
  await fs.writeFile(join(directory, 'price.tmp'), '146\n');
  await fs.writeFile(join(directory, 'fullest'), '57\n');
  await app.uninstall(remote, quiet);
  await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
});

test('files of another app are refused before any command', async t => {
  const { unit, install, files } = await setup(t);
  const good = { ...files };
  const edited = (name, from, to) => [name, Buffer.from(good[name].toString().replace(from, to))];
  const wrong = [
    [LIBRARY, Buffer.from(good[LIBRARY].toString('latin1').replace('trip-cost', 'trip-fuel'), 'latin1')],
    edited(MANIFEST, '<id>236</id>', '<id>223</id>'),
    edited(XML, 'text="Trip Cost"', 'text="Trip and Fuel"'),
    [TEXTS, zip({ 'de.txt': '100000=de\n1=Trip and Fuel\n2=Trip and Fuel\n' })],
    [IMAGES, zip({ '55000.png': '' })],
  ];
  for (const [name, data] of wrong) {
    files[name] = data;
    await assert.rejects(install(), /is not a Trip Cost file|is damaged/);
    files[name] = good[name];
  }
  files.nbt_trip = helper('', '/fs/ram3/trip-and-fuel-distance\0');
  await assert.rejects(install(), /Invalid nbt_trip/);
  assert.deepEqual(unit.sent, []);
});

test('the RAM files are the ones the page uses', async () => {
  const header = await fs.readFile(join(__dirname, '../../ram_files.h'), 'utf8');
  for (const path of [LOGS.LOG, LOGS.READER, DISTANCE.slice(0, -1)]) assert.ok(header.includes('"' + path + '"'));
});

test('a price set on the page survives an update, and a wrong one is never guessed', async t => {
  const { directory, install, remote } = await setup(t);
  const file = join(directory, 'price');
  const now = async () => (await app.status(remote, quiet)).dids;
  assert.deepEqual(app.settingsFields.map(({ key }) => key), ['price', 'tank', 'units']);
  await install({ dids: { price: '145' } });
  assert.equal(await fs.readFile(file, 'utf8'), '145\n');
  // what the page writes after a few presses
  await fs.writeFile(file, '147\n');
  const shown = await now();
  assert.equal(shown.price, '147');
  await install();
  assert.equal((await now()).price, '147');
  await install({ dids: shown });
  assert.equal(await fs.readFile(file, 'utf8'), '147\n');
  for (const price of ['49', '301', '1.45', '0145', '-145', 'x']) {
    await assert.rejects(install({ dids: { price } }), /fuel price has to be/);
  }
  await fs.writeFile(file, '1.47\n');
  assert.equal((await now()).price, '');
  await install({ dids: { price: '' } });
  await assert.rejects(fs.stat(file), { code: 'ENOENT' });
});

test('the page takes the same range of prices as the Manager', async () => {
  const { FIELD } = require('#nbt/price-setting');
  const page = await fs.readFile(join(__dirname, '../../page/price.hpp'), 'utf8');
  const [, lowest, highest] = page.match(/lowest = (\d+), highest = (\d+)/);
  assert.deepEqual([FIELD.amount.lowest, FIELD.amount.highest], [Number(lowest), Number(highest)]);
});

test('the learned tank size survives an update and does not count as a choice', async t => {
  const { directory, install, remote, files } = await setup(t);
  await install({ dids: { tank: '' } });
  await fs.writeFile(join(directory, 'fullest'), '57\n');
  await install();
  assert.equal(await fs.readFile(join(directory, 'fullest'), 'utf8'), '57\n');
  assert.equal((await app.status(remote, quiet)).dids.tank, '');
  assert.deepEqual(await app.checkUpdate?.(remote, { files }) ?? { current: true }, { current: true });
  const [first] = app.settingsFields.find(({ key }) => key === 'tank').options;
  assert.match(first.label, /^Automatic/);
  assert.equal(require('#nbt/tank-setting').FIELD.options[0].label, 'Not set');
});
