// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the My BMW package and of the choices behind its buttons
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { elf } = require('#tools/fake-payload');
const { helper, logger, zip } = require('#tools/fake-sport');
const app = require('../descriptor');
const { match, prepareFiles } = require('../channels');
const { DIRECTORY, LIBRARY, LOGS, MANIFEST, PAYLOAD, managedPath } = require('../paths');
const { stage } = require('../stage');
const quiet = () => {};
const N55 = { '12': 'MEVD172Y', '18': 'GSB231' };
const XML = '<pluginApps><pluginApp text="My BMW"><imageIdModel id="31" imageId="55000"/>' +
  '<imageIdModel id="90" imageId="56550"/><image id="131" model="31"></image></pluginApp></pluginApps>';

test('the Manager lists the app with its author, and its needs', () => {
  const root = join(__dirname, '../../../..');
  const entry = discoverApps(root).get('my-dash');
  const card = require('../../app.json');
  assert.equal(entry.name, 'My BMW');
  assert.deepEqual(card.authors, [{ name: 'Elektrik1', github: 'Elektrik1' }]);
  for (const word of [/MHD\+/, /xDelete Live/, /map 1 to 4/]) assert.match(card.description, word);
  assert.ok(require(join(root, 'package.json')).build.files.includes(card.image));
});

async function setup(t) {
  const root = await fs.mkdtemp(join(tmpdir(), 'my-dash-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  const images = {};
  for (let id = 55000; id <= 57023; ++id) {
    if (id <= 56883 || id >= 56900) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  }
  const written = {
    'MyDash.xml': XML,
    'MyDash_ALL_Texts.zip': zip({ 'de.txt': '100000=de\n1=My BMW\n2=My BMW\n' }),
    'MyDash_ALL_Images.zip': zip(images),
    nbt_sport: helper('my-dash'),
    nbt_log: logger(),
    nbt_switch: helper('', '/fs/ram3/my-dash-outcome\0'),
    [LIBRARY]: Buffer.concat([elf(['pluginAppInfo'], ['app_export', 'core_export']),
      Buffer.from('MyDash\0my-dash-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]),
    'symbols.txt': 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n',
  };
  for (const [name, data] of Object.entries(written)) await fs.writeFile(join(root, name), data);
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  const target = join(root, 'staged');
  await stage(root, target);
  const { providers, files } = await app.loadPayload(target, true);
  const remote = app.remote(unit);
  const install = dids => app.install(remote, providers, files, quiet, () => {}, dids && { dids });
  return { directory: unit.path(DIRECTORY), unit, remote, install, files };
}

test('it installs only into its own folder and starts none of its programs', async t => {
  const { directory, unit, install, files, remote } = await setup(t);
  assert.equal(DIRECTORY, '/var/opt/hmi/data/rw/Plugins/MyDash');
  await install(N55);
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed', 'channels', 'channels.sgbd'].sort());
  for (const name of PAYLOAD) assert.deepEqual(await fs.readFile(join(directory, name)), files[name]);
  assert.deepEqual(await app.checkUpdate(remote, { files }), { current: true });
  const other = { ...files, nbt_log: Buffer.from('other') };
  assert.deepEqual(await app.checkUpdate(remote, { files: other }), { current: false });
  assert.ok(unit.sent.some(c => c.startsWith("chmod 0755 '" + managedPath('nbt_switch') + ".tmp'")));
  assert.ok(unit.sent.every(c => !/--once|LD_LIBRARY_PATH|nbt_switch (map|flap|cooling|drive)/.test(c)));
  await app.uninstall(remote, quiet);
  await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
});

test('another app\'s files are refused before any command', async t => {
  const { unit, install, files } = await setup(t);
  const wrong = { [MANIFEST]: ['<id>234</id>', '<id>216</id>'], 'MyDash.xml': ['text="My BMW"', 'text="xDrive"'] };
  for (const [name, [from, to]] of Object.entries(wrong)) {
    const good = files[name];
    files[name] = Buffer.from(good.toString().replace(from, to));
    await assert.rejects(install(N55), /is not a My BMW file|is damaged/);
    files[name] = good;
  }
  files.nbt_switch = helper();
  await assert.rejects(install(N55), /nbt_switch/);
  assert.deepEqual(unit.sent, []);
});

test('the buttons are off until their tool is chosen, and the choices are kept', async t => {
  const { directory, install, remote } = await setup(t);
  const lines = async () => (await fs.readFile(join(directory, 'channels'), 'utf8')).trimEnd().split('\n');
  await install(N55);
  assert.equal((await lines()).length, 16);
  assert.equal((await lines())[12], '-');
  assert.equal((await app.status(remote, quiet)).dids.drive_control, '');
  await install({ ...N55, flap_control: 'mhd', drive_control: 'xdelete' });
  assert.equal((await lines())[12], '19 400B 1 1 1 0 0 @10');
  const { dids } = await app.status(remote, quiet);
  assert.deepEqual(dids, { ...N55, flap_control: 'mhd', cooling_control: '', drive_control: 'xdelete',
    units: 'automatic' });
});

test('the chosen units are written for the page, and read back', async t => {
  const { directory, install, remote } = await setup(t);
  assert.ok(app.settingsFields.some(field => field.key === 'units'));
  for (const units of ['imperial', 'metric', 'automatic']) {
    await install({ ...N55, units });
    assert.equal(await fs.readFile(join(directory, 'units'), 'utf8'), units + '\n');
    assert.equal((await app.status(remote, quiet)).dids.units, units);
  }
});

test('with a manual gearbox its temperature is not read', async t => {
  const { directory, install, remote } = await setup(t);
  const line = async () => (await fs.readFile(join(directory, 'channels'), 'utf8')).split('\n')[9];
  await install(N55);
  assert.match(await line(), /^18 /);
  await install({ ...N55, '18': 'manual' });
  assert.equal(await line(), '-');
  const { dids } = await app.status(remote, quiet);
  assert.equal(dids['18'], 'manual');
});

// no compiler runs in this test, so the page's size is checked against the shared limit here
test('the page fits the image models a Sport page holds', () => {
  const read = path => require('node:fs').readFileSync(join(__dirname, '../../../..', path), 'utf8');
  const number = (path, name) => Number(read(path).match(new RegExp(name + ' = (\\d+)'))[1]);
  const ids = 'apps/my-dash/page/images.hpp';
  const models = number(ids, 'LAST_MODEL') - number(ids, 'FIRST_MODEL') + 1;
  // iDrive draws 60 images of a page, and the toolbar's buttons use model ids from 101
  assert.ok(models <= number('platform/sport-page/screen.hpp', 'max_images'), String(models));
  assert.ok(number(ids, 'LAST_MODEL') <= 100);
});

test('a petrol engine other than MEVD172Y reads the battery voltage of its profile', () => {
  const lines = table => prepareFiles({ '12': table }).channels.toString().trimEnd().split('\n');
  assert.equal(lines('S55').length, 16);
  assert.equal(lines('S55')[10], '12 402B 2 0.00025 1 6 0 @2');
  // the F10 M5's own lines: battery voltage at the sensor and coolant target, as read in a car
  assert.equal(lines('S63TU_R0')[10], '12 586A 2 0.00025 1 6 0');
  assert.equal(lines('S63TU_R0')[13], '12 4310 2 0.01 1 0 1');
  assert.equal(lines('MEVD172Y')[10], '12 586A 2 0.00025 1 6 0');
});

test('a petrol engine with a pressure sensor reads its oil pressure and its target from the profile', () => {
  const lines = table => prepareFiles({ '12': table }).channels.toString().trimEnd().split('\n');
  assert.match(lines('MEVD1724')[14], /^12 586F 2 /);
  assert.equal(lines('MEVD1724')[15], '12 5862 2 1 1 0 0');
  assert.equal(lines('MEVD1724')[13], '12 4310 2 0.01 1 0 1');
  for (const table of ['MEVD1725', 'N55_ALP', 'S55']) assert.equal(lines(table)[13], '12 4310 2 0.01 1 0 1', table);
  assert.equal(lines('S63TU_R0')[14], '-');
});

test('a diesel table reads soot for the oil pressure and offers no MHD+ buttons', () => {
  const settings = { '12': 'D72N47A0', flap_control: 'mhd', drive_control: 'xdelete', '18': 'manual' };
  const { channels, tables } = prepareFiles(settings);
  const lines = channels.toString().trimEnd().split('\n');
  assert.equal(lines.length, 16);
  assert.equal(lines[10], '12 4201 2 0.389105 1000 0 0 list');
  for (const i of [5, 9, 11, 13, 15]) assert.equal(lines[i], '-', 'line ' + i);
  assert.match(lines[14], /^12 44BE 2 0\.015259 1 0 0 list$/);
  assert.equal(JSON.parse(tables).engine, 'diesel');
  assert.equal(JSON.parse(tables).flap_control, '');
  assert.equal(match(channels.toString(), tables.toString()).engine, 'diesel');
  assert.equal(JSON.parse(prepareFiles(N55).tables).engine, undefined);
  const field = key => app.settingsFields.find(entry => entry.key === key);
  assert.equal(field('flap_control').petrolOnly, true);
  assert.deepEqual(['D72N47A0', 'MEVD172Y'].map(table =>
    field('12').options.find(option => option.value === table).preview), ['diesel', undefined]);
});

test('a button that was not chosen is not on the toolbar, nor an MHD+ one on a diesel', () => {
  const xml = require('node:fs').readFileSync(join(__dirname, '../../page/template.xml'));
  const actions = settings => [...app.tailor({ 'MyDash.xml': xml }, prepareFiles(settings).tables)['MyDash.xml']
    .toString().matchAll(/<button action="(\d+)"/g)].map(found => Number(found[1]));
  assert.deepEqual(actions({}), [21]);
  assert.deepEqual(actions({ ...N55, flap_control: 'mhd', drive_control: 'xdelete' }), [21, 22, 23, 24]);
  const all = { flap_control: 'mhd', cooling_control: 'mhd', drive_control: 'xdelete' };
  assert.deepEqual(actions({ ...N55, ...all }), [21, 22, 23, 24, 25]);
  assert.deepEqual(actions({ ...N55, cooling_control: 'mhd' }), [21, 25]);
  assert.deepEqual(actions({ '12': 'D72N47A0', ...all }), [21, 23]);
  assert.deepEqual(actions({ ...N55, drive_control: 'xdelete' }), [21, 23]);
  assert.deepEqual(actions({ '12': 'D72N47A0', flap_control: 'mhd', drive_control: 'xdelete' }), [21, 23]);
  assert.deepEqual(actions({ '12': 'D72N47A0' }), [21]);
});

test('there is a preview picture for every combination of choices', () => {
  const root = join(__dirname, '../../../..');
  const { previews } = require('../../app.json');
  const words = key => app.settingsFields.find(field => field.key === key).options.map(option => option.preview);
  for (const engine of ['', 'diesel']) {
    for (const box of ['', words('18').find(Boolean)]) {
      for (const flap of engine ? [''] : ['', words('flap_control')[1]]) {
        for (const awd of ['', words('drive_control')[1]]) {
          const path = previews[[engine, box, flap, awd].filter(Boolean).join('+')];
          assert.ok(path && require('node:fs').existsSync(join(root, path)), [engine, box, flap, awd].join('+'));
        }
      }
    }
  }
  assert.equal(Object.keys(previews).length, 12);
});

test('a button without an engine table, an unknown choice and edited files are refused', () => {
  assert.throws(() => prepareFiles({ flap_control: 'mhd' }), /engine control unit table/);
  assert.throws(() => prepareFiles({ ...N55, drive_control: 'other' }), /Unknown choice/);
  assert.equal(prepareFiles({}).channels, null);
  const { channels, tables } = prepareFiles({ ...N55, flap_control: 'mhd' });
  assert.equal(match(channels.toString(), tables.toString()).flap_control, 'mhd');
  assert.equal(match(channels.toString(), 'not json'), null);
  // files of an install from before the cooling had its own choice
  assert.equal(tables.includes('cooling_control'), false);
  const cool = prepareFiles({ ...N55, cooling_control: 'mhd' });
  assert.equal(match(cool.channels.toString(), cool.tables.toString()).cooling_control, 'mhd');
});

test('the page and nbt_switch name the same RAM files as the Manager', async () => {
  const header = await fs.readFile(join(__dirname, '../../ram_files.h'), 'utf8');
  for (const path of [LOGS.LOG, LOGS.READER, '/fs/ram3/my-dash-outcome', '/fs/ram3/mynbt-manager.lock']) {
    assert.ok(header.includes('"' + path + '"'), path);
  }
});
