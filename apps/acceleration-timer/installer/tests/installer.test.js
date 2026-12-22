// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the Acceleration Timer package using the Apps Manager filesystem transport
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
const IMAGES = 'AccelerationTimer_ALL_Images.zip';
const TEXTS = 'AccelerationTimer_ALL_Texts.zip';
const XML = 'AccelerationTimer.xml';
const library = (imports = ['app_export', 'core_export']) => Buffer.concat([elf(['pluginAppInfo'], imports),
  Buffer.from('AccelerationTimer\0/fs/ram3/acceleration-timer-want\0' +
    '_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]);

const artwork = {
  classic: { model: 43, image: 55076, ranges: [[55000, 55078]] },
  basic: { model: 201, image: 55602,
    ranges: [[55001, 55012], [55017, 55028], [55100, 55141], [55600, 55600], [55602, 55976], [55980, 55993]] },
  gauges: { model: 209, image: 55612,
    ranges: [[55600, 55820]] },
  bars: { model: 202, image: 55604,
    ranges: [[55600, 55830]] },
};

function imageArchive(style) {
  const images = {};
  for (const [first, last] of artwork[style].ranges) {
    for (let id = first; id <= last; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  }
  return zip(images);
}

async function setup(t, expected = 'basic') {
  const { model, image } = artwork[expected];
  const root = await fs.mkdtemp(join(tmpdir(), 'acceleration-timer-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  await fs.writeFile(join(root, TEXTS), zip({ 'de.txt': '100000=de\n1=Acceleration\n2=Acceleration\n' }));
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  const page = expected === 'classic'
    ? '<imageIdModel id="31" imageId="55000"/><hmiState id="10"><image id="131" model="31"></image></hmiState>'
    : '<imageIdModel id="200" imageId="55600"/><image id="300" model="200"></image>';
  await fs.writeFile(join(root, XML), '<pluginApps><pluginApp text="Acceleration">' + page +
    `<imageIdModel id="${model}" imageId="${image}"/></pluginApp></pluginApps>`);
  await fs.writeFile(join(root, IMAGES), imageArchive(expected));
  await fs.writeFile(join(root, 'nbt_sport'), helper('acceleration-timer'));
  await fs.writeFile(join(root, 'nbt_log'), logger());
  await fs.writeFile(join(root, LIBRARY), library());
  await fs.writeFile(join(root, 'symbols.txt'), 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n');
  const target = join(root, 'staged');
  await stage(root, target);
  assert.deepEqual((await fs.readdir(target)).sort(), [...PAYLOAD, 'symbols.txt'].sort());
  const { providers, files, style } = await app.loadPayload(target, true);
  assert.equal(style, expected);
  const remote = app.remote(unit);
  const install = () => app.install(remote, providers, files, quiet);
  return { root, directory: unit.path(DIRECTORY), unit, remote, install, files };
}

for (const { id } of [...require('../../app.json').styles, { id: 'classic' }]) {
  test(`stage and install ${id} with matching artwork`, async t => {
    const { install, files, unit } = await setup(t, id);
    const original = files[IMAGES];
    files[IMAGES] = imageArchive(id === 'basic' ? 'gauges' : 'basic');
    await assert.rejects(install(), /is damaged/);
    assert.deepEqual(unit.sent, []);
    files[IMAGES] = original;
    await install();
  });
}

test('seven files in its own folder, its own reader copy and no reader launch', async t => {
  const { directory, unit, install, files, remote } = await setup(t);
  assert.equal(app.fileCount, 7);
  assert.notEqual(DIRECTORY, PERFORMANCE);
  await install();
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
    [LIBRARY, Buffer.from(good[LIBRARY].toString('latin1').replace('acceleration-timer', 'boost-sport'), 'latin1')],
    edited(MANIFEST, '<id>217</id>', '<id>216</id>'),
    edited(XML, 'imageId="55602"', 'imageId="0"'),
    edited(XML, 'text="Acceleration"', 'text="Performance"'),
    [TEXTS, zip({ 'de.txt': '100000=de\n1=Performance\n2=Boost\n' })],
    [IMAGES, zip({ '55600.png': '' })],
  ];
  for (const [name, data] of wrong) {
    files[name] = data;
    await assert.rejects(install(), /is not an Acceleration Timer file|is damaged/);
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
