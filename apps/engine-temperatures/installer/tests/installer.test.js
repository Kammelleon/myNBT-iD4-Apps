// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the Temperatures package using the Apps Manager filesystem transport
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { elf } = require('#tools/fake-payload');
const { helper, logger, zip } = require('#tools/fake-sport');
const app = require('../descriptor');
// Performance's folder and log, which this app must never touch
const PERFORMANCE = '/var/opt/hmi/data/rw/Plugins/BoostSport';
const PERFORMANCE_LOG = '/fs/ram3/boost-sport-page.log';
const { DIRECTORY, LIBRARY, LOGS, MANIFEST, PAYLOAD, managedPath } = require('../paths');
const { stage } = require('../stage');
const quiet = () => {};
const IMAGES = 'Temperatures_ALL_Images.zip';
const TEXTS = 'Temperatures_ALL_Texts.zip';
const XML = 'Temperatures.xml';
const library = (imports = ['app_export', 'core_export']) => Buffer.concat([elf(['pluginAppInfo'], imports),
  Buffer.from('Temperatures\0/fs/ram3/temperatures-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]);

const styles = {
  classic: { image: 55001, ranges: [[55000, 55065]] },
  basic: { image: 55012, ranges: [[55000, 55356]] },
  gauges: { image: 55004, ranges: [[55000, 55173]] },
  bars: { image: 55010, ranges: [[55000, 55003], [55010, 55097], [55100, 55141], [55150, 55191]] },
  'classic-manual': { image: 55501, first: 55500, ranges: [[55500, 55565]] },
  'basic-manual': { image: 55012, first: 55500,
    ranges: [[55001, 55012], [55037, 55167], [55199, 55211], [55229, 55351], [55355, 55356], [55500, 55503]] },
  'gauges-manual': { image: 55004, first: 55500,
    ranges: [[55004, 55051], [55084, 55119], [55144, 55173], [55500, 55503]] },
  'bars-manual': { image: 55010, first: 55500,
    ranges: [[55010, 55057], [55100, 55141], [55174, 55191], [55500, 55503]] },
};

async function setup(t, style = 'gauges') {
  const { image, first: page = 55000, ranges } = styles[style];
  const root = await fs.mkdtemp(join(tmpdir(), 'engine-temperatures-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  await fs.writeFile(join(root, TEXTS), zip({ 'de.txt': '100000=de\n1=Temperatures\n2=Temperatures\n' }));
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  const classic = style.startsWith('classic');
  const base = classic ? 31 : 200;
  await fs.writeFile(join(root, XML), '<pluginApps><pluginApp text="Temperatures">' +
    (classic ? '<hmiState id="10"/>' : '') +
    `<imageIdModel id="${base}" imageId="${page}"/>` +
    `<imageIdModel id="${classic ? 34 : 202}" imageId="${image}"/>` +
    `<image id="${base + 100}" model="${base}"></image></pluginApp></pluginApps>`);
  const images = {};
  for (const [first, last] of ranges) {
    for (let id = first; id <= last; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  }
  await fs.writeFile(join(root, IMAGES), zip(images));
  await fs.writeFile(join(root, 'nbt_sport'), helper('temperatures'));
  await fs.writeFile(join(root, 'nbt_log'), logger());
  await fs.writeFile(join(root, LIBRARY), library());
  await fs.writeFile(join(root, 'symbols.txt'), 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n');
  const target = join(root, 'staged');
  await stage(root, target);
  assert.deepEqual((await fs.readdir(target)).sort(), [...PAYLOAD, 'symbols.txt'].sort());
  const { providers, files, style: detected } = await app.loadPayload(target, true);
  assert.equal(detected, style);
  const remote = app.remote(unit);
  const install = settings => app.install(remote, providers, files, quiet, () => {}, settings);
  return { root, directory: unit.path(DIRECTORY), unit, remote, install, files };
}

for (const style of Object.keys(styles)) {
  test('install and identify ' + style, async t => {
    const { install, remote, files, unit } = await setup(t, style);
    const xml = files[XML];
    const other = styles[style.startsWith('basic') ? 'bars' : 'basic'];
    const settings = { style: style.replace('-manual', '') };
    files[XML] = Buffer.from(xml.toString().replace(styles[style].image, other.image));
    const error = style.startsWith('classic') ? /is not a Temperatures file/ : /is damaged/;
    await assert.rejects(install(settings), error);
    assert.deepEqual(unit.sent, []);
    files[XML] = xml;
    await install(settings);
    assert.equal((await app.status(remote, quiet)).style, settings.style);
  });
}

test('seven files in its own folder, its own reader copy and no reader launch', async t => {
  const { directory, unit, install, files, remote } = await setup(t);
  assert.equal(app.fileCount, 7);
  assert.notEqual(DIRECTORY, PERFORMANCE);
  // no table chosen: every value is off in the channels file, never a built-in table
  await install();
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed', 'channels'].sort());
  assert.equal((await fs.readFile(join(directory, 'channels'))).toString(), '-\n-\n-\n-\n');
  // a chosen diesel table is written as the channels file, with '-' for what it lacks; its identity is kept alongside
  await install({ dids: { '12': 'D72N47A0', '18': '' } });
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed', 'channels', 'channels.sgbd'].sort());
  assert.equal((await fs.readFile(join(directory, 'channels'))).toString(),
    '12 4843 2 0.01 1 -100 0 list\n-\n12 4517 2 0.01 1 -100 0 list\n12 4A98 2 0.001526 1 0 0 list\n');
  assert.equal((await fs.readFile(join(directory, 'channels.sgbd'))).toString(), '{"12":"D72N47A0","18":""}\n');
  // both units Not selected: every value off, never a built-in table, and the kept identity is cleared
  await install({ dids: { '12': '', '18': '' } });
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed', 'channels'].sort());
  assert.equal((await fs.readFile(join(directory, 'channels'))).toString(), '-\n-\n-\n-\n');
  for (const name of PAYLOAD) assert.deepEqual(await fs.readFile(join(directory, name)), files[name]);
  assert.ok(unit.sent.some(c => c.startsWith("chmod 0755 '" + managedPath('nbt_sport') + ".tmp'")));
  assert.ok(unit.sent.every(c => !/--once|LD_LIBRARY_PATH|boost-sport|BoostSport/.test(c)));
  await assert.rejects(remote.run("rm -f '" + PERFORMANCE + "/nbt_sport'"), /outside/);
  await app.uninstall(remote, quiet);
  await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
});

test('Performance files and another app\'s reader are refused before any command', async t => {
  const { unit, install, files } = await setup(t);
  const good = { ...files };
  const edited = (name, from, to) => [name, Buffer.from(good[name].toString().replace(from, to))];
  const wrong = [
    [LIBRARY, Buffer.from(good[LIBRARY].toString('latin1').replace('temperatures', 'boost-sport'), 'latin1')],
    edited(MANIFEST, '<id>225</id>', '<id>216</id>'),
    edited(XML, 'text="Temperatures"', 'text="Performance"'),
    edited(XML, 'imageId="55004"', 'imageId="55013"'),
    [TEXTS, zip({ 'de.txt': '100000=de\n1=Performance\n2=Boost\n' })],
    [IMAGES, zip({ '55000.png': '' })],
  ];
  for (const [name, data] of wrong) {
    files[name] = data;
    await assert.rejects(install(), /is not a Temperatures file|is damaged/);
    files[name] = good[name];
  }
  files.nbt_sport = helper();
  await assert.rejects(install(), /Invalid nbt_sport: wrong helper/);
  assert.deepEqual(unit.sent, []);
});

test('logs are the app\'s own and paths match its RAM file names', async t => {
  const { root, remote, unit } = await setup(t);
  const header = await fs.readFile(join(__dirname, '../../ram_files.h'), 'utf8');
  for (const path of [LOGS.LOG, LOGS.READER]) assert.ok(header.includes('"' + path + '"'));
  assert.ok(header.includes('"/fs/ram3/boost-and-torque-reader.lock"'));
  for (const path of [LOGS.LOG, LOGS.READER]) {
    await fs.writeFile(unit.path(path), path);
    await app.saveLogs(remote, root, quiet);
    assert.equal(await fs.readFile(join(root, path.split('/').pop()), 'utf8'), path);
  }
  await assert.rejects(remote.readLog(PERFORMANCE_LOG), /outside/);
});
