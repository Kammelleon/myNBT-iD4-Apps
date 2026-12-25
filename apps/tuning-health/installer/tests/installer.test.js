// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the Tuning Health package using the Apps Manager filesystem transport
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
const IMAGES = 'TuningHealth_ALL_Images.zip';
const TEXTS = 'TuningHealth_ALL_Texts.zip';
const XML = 'TuningHealth.xml';
const library = (imports = ['app_export', 'core_export']) => Buffer.concat([elf(['pluginAppInfo'], imports),
  Buffer.from('TuningHealth\0/fs/ram3/tuning-health-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]);

const styles = {
  classic: { image: 55111, ranges: [[55000, 55222]] },
  basic: { image: 55012, ranges: [[55000, 55537], [55600, 55609], [55620, 55685]] },
  gauges: { image: 55006, ranges: [[55000, 55093], [55100, 55152], [55200, 55373],
    [55380, 55385], [55600, 55637], [55640, 55669], [55700, 55752]] },
  bars: { image: 55020, ranges: [[55000, 55005], [55010, 55143], [55170, 55206], [55210, 55313],
    [55320, 55325]] },
};

async function setup(t, style = 'gauges') {
  const { image, ranges } = styles[style];
  const root = await fs.mkdtemp(join(tmpdir(), 'tuning-health-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  await fs.writeFile(join(root, TEXTS), zip({ 'de.txt': '100000=de\n1=Health\n2=Health\n' }));
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  await fs.writeFile(join(root, XML), '<pluginApps><pluginApp text="Health">' +
    '<imageIdModel id="31" imageId="55000"/>' +
    (style === 'classic' ? '<hmiState id="10"/>' : '') +
    `<imageIdModel id="${style === 'classic' ? 32 : 33}" imageId="${image}"/>` +
    '<image id="131" model="31"></image></pluginApp></pluginApps>');
  const images = {};
  for (const [first, last] of ranges) {
    for (let id = first; id <= last; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  }
  await fs.writeFile(join(root, IMAGES), zip(images));
  await fs.writeFile(join(root, 'nbt_sport'), helper('tuning-health'));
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
    const other = styles[style === 'basic' ? 'bars' : 'basic'];
    files[XML] = Buffer.from(xml.toString().replace(styles[style].image, other.image));
    const error = style === 'classic' ? /is not a Tuning Health file/ : /is damaged/;
    await assert.rejects(install({ style }), error);
    assert.deepEqual(unit.sent, []);
    files[XML] = xml;
    await install({ style });
    assert.equal((await app.status(remote, quiet)).style, style);
  });
}

test('seven files in its own folder, its own reader copy and no reader launch', async t => {
  const { directory, unit, install, files, remote } = await setup(t);
  assert.equal(app.fileCount, 7);
  assert.notEqual(DIRECTORY, PERFORMANCE);
  // no table chosen: every value is off in the channels file, never a built-in table
  await install();
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed', 'channels'].sort());
  assert.equal((await fs.readFile(join(directory, 'channels'))).toString(), '-\n'.repeat(9));
  // a chosen diesel table is written as the channels file, with '-' for what it lacks; its identity is kept alongside
  await install({ dids: { '12': 'D72N47A0' } });
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed', 'channels', 'channels.sgbd'].sort());
  assert.equal((await fs.readFile(join(directory, 'channels'))).toString(),
    '12 4841 2 0.091554 1 0 0 list\n12 42C8 2 0.091554 1 0 0 list\n12 4748 2 0.0045777 1 0 0 list\n' +
    '12 4715 2 0.0045777 1 0 0 list\n12 4AF4 2 0.001 1 0 0 list\n-\n' +
    '12 4843 2 0.01 1 -100 0 list\n12 4CF0 2 0.030518 1 0 0 list\n' +
    '12 4517 2 0.01 1 -100 0 list\n');
  assert.equal((await fs.readFile(join(directory, 'channels.sgbd'))).toString(), '{"12":"D72N47A0"}\n');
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
    [LIBRARY, Buffer.from(good[LIBRARY].toString('latin1').replace('tuning-health', 'boost-sport'), 'latin1')],
    edited(MANIFEST, '<id>226</id>', '<id>216</id>'),
    edited(XML, 'text="Health"', 'text="Performance"'),
    edited(XML, 'imageId="55006"', 'imageId="55011"'),
    [TEXTS, zip({ 'de.txt': '100000=de\n1=Performance\n2=Boost\n' })],
    [IMAGES, zip({ '55000.png': '' })],
  ];
  for (const [name, data] of wrong) {
    files[name] = data;
    await assert.rejects(install(), /is not a Tuning Health file|is damaged/);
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
