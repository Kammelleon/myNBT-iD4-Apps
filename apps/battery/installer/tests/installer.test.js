// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the Battery package using the Apps Manager filesystem transport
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
const IMAGES = 'Battery_ALL_Images.zip';
const TEXTS = 'Battery_ALL_Texts.zip';
const XML = 'Battery.xml';
const library = (imports = ['app_export', 'core_export']) => Buffer.concat([elf(['pluginAppInfo'], imports),
  Buffer.from('Battery\0/fs/ram3/battery-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]);

const column = [[55070, 55117], [55120, 55157], [55160, 55163]];
const styles = {
  classic: { model: 33, image: 55007, ranges: [[55000, 55072]] },
  basic: { model: 206, image: 55100,
    ranges: [[55000, 55008], [55032, 55079], [55100, 55181], [55190, 55222], [55230, 55233], [55400, 55415]] },
  gauges: { model: 210, image: 55178,
    ranges: [[55000, 55008], [55032, 55047], ...column, [55170, 55233], [55250, 55313], [55400, 55415]] },
  bars: { model: 210, image: 55170, ranges: [[55000, 55008], [55010, 55011], [55016, 55063], ...column,
    [55170, 55170], [55180, 55195], [55200, 55271], [55400, 55415]] },
};
// the lines of an N55 and of a DDE7, in the order of the reader table
const PETROL = '12 402B 2 0.00025 1 6 0 @2\n12 402B 2 0.08 1 -200 0 @4\n12 402B 2 0.1 1 0 1 @0\n' +
  '12 4604 2 0.125 1 0 1\n12 5898 2 0.001 1 0 0\n' +
  ['586B', '586C', '586E'].map(did => '12 ' + did + ' 1 14.9333334 1 0 0\n').join('');
const DIESEL = '12 428D 2 0.00025 1 6 0 list\n12 4286 2 0.08 1 -200 0 list\n12 428C 2 0.009237 1 -50 0 list\n' +
  '12 4290 1 1 1 0 0 list\n12 4283 2 0.1 1 0 0 list\n' +
  ['4289', '428A', '428B'].map(did => '12 ' + did + ' 1 14.933333 1 0 0 list\n').join('');

async function setup(t, style = 'gauges') {
  const { model, image, ranges } = styles[style];
  const root = await fs.mkdtemp(join(tmpdir(), 'battery-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  await fs.writeFile(join(root, TEXTS), zip({ 'de.txt': '100000=de\n1=Battery\n2=Battery\n' }));
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  const classic = style === 'classic';
  const base = classic ? 31 : 200;
  await fs.writeFile(join(root, XML), '<pluginApps><pluginApp text="Battery">' +
    (classic ? '<hmiState id="10"/>' : '') +
    `<imageIdModel id="${base}" imageId="55000"/>` +
    `<imageIdModel id="${model}" imageId="${image}"/>` +
    `<image id="${base + 100}" model="${base}"></image></pluginApp></pluginApps>`);
  const images = {};
  for (const [first, last] of ranges) {
    for (let id = first; id <= last; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  }
  await fs.writeFile(join(root, IMAGES), zip(images));
  await fs.writeFile(join(root, 'nbt_sport'), helper('battery'));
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
    const { model, image } = styles[style === 'basic' ? 'bars' : 'basic'];
    files[XML] = Buffer.from(xml.toString().replace(
      `id="${styles[style].model}" imageId="${styles[style].image}"`, `id="${model}" imageId="${image}"`));
    const error = style === 'classic' ? /is not a Battery file/ : /is damaged/;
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
  // no table chosen: no channels file, so the page asks for nothing
  await install();
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed'].sort());
  const written = name => fs.readFile(join(directory, name), 'utf8');
  await install({ dids: { '12': 'MEVD172Y' } });
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed', 'channels', 'channels.sgbd'].sort());
  assert.equal(await written('channels'), PETROL);
  assert.equal(await written('channels.sgbd'), '{"12":"MEVD172Y"}\n');
  await install({ dids: { '12': 'D72N47A0' } });
  assert.equal(await written('channels'), DIESEL);
  // a hybrid without an alternator still has a battery, and every engine unit is offered
  await install({ dids: { '12': 'MSD85YL6' } });
  assert.match(await written('channels'), /@0\n-\n-\n12 586B /);
  const engines = Object.values(require('#nbt/profiles').PROFILES).filter(({ ecu }) => ecu === '12');
  assert.equal(app.settingsFields[0].options.length, 1 + engines.length);
  await install({ dids: { '12': '' } });
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed'].sort());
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
    [LIBRARY, Buffer.from(good[LIBRARY].toString('latin1').replace('battery', 'boost-sport'), 'latin1')],
    edited(MANIFEST, '<id>231</id>', '<id>216</id>'),
    edited(XML, 'text="Battery"', 'text="Performance"'),
    edited(XML, 'imageId="55178"', 'imageId="55009"'),
    [TEXTS, zip({ 'de.txt': '100000=de\n1=Performance\n2=Boost\n' })],
    [IMAGES, zip({ '55000.png': '' })],
  ];
  for (const [name, data] of wrong) {
    files[name] = data;
    await assert.rejects(install(), /is not a Battery file|is damaged/);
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
