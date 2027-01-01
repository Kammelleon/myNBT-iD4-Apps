// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the Cylinder balance package using the Apps Manager filesystem transport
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
const IMAGES = 'CylinderBalance_ALL_Images.zip';
const TEXTS = 'CylinderBalance_ALL_Texts.zip';
const XML = 'CylinderBalance.xml';
const library = (imports = ['app_export', 'core_export']) => Buffer.concat([elf(['pluginAppInfo'], imports),
  Buffer.from('CylinderBalance\0/fs/ram3/cylinder-balance-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]);

// the lines of an N20, whose cylinders do not follow the order of the DIDs, and of a DDE7
const PETROL = ['4A30', '4A35', '4A34', '4A32'].map(did => '12 ' + did + ' 2 0.00710545 1 0 1\n').join('') + '-\n'.repeat(5);
const DIESEL = [1, 2, 3, 4, 5, 6].map(i => '12 559' + i + ' 2 0.003052 1 -100 0 list\n').join('') +
  '-\n-\n12 5956 1 1 1 0 0 list\n';

async function setup(t) {
  const root = await fs.mkdtemp(join(tmpdir(), 'cylinders-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  await fs.writeFile(join(root, TEXTS), zip({ 'de.txt': '100000=de\n1=Cylinder balance\n2=Cylinder balance\n' }));
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  await fs.writeFile(join(root, XML), '<pluginApps><pluginApp text="Cylinder balance"><hmiState id="10"/>' +
    '<imageIdModel id="31" imageId="55000"/><imageIdModel id="33" imageId="55002"/>' +
    '<image id="133" model="33"></image></pluginApp></pluginApps>');
  const images = {};
  for (let id = 55000; id <= 55043; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  await fs.writeFile(join(root, IMAGES), zip(images));
  await fs.writeFile(join(root, 'nbt_sport'), helper('cylinder-balance'));
  await fs.writeFile(join(root, 'nbt_log'), logger());
  await fs.writeFile(join(root, LIBRARY), library());
  await fs.writeFile(join(root, 'symbols.txt'), 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n');
  const target = join(root, 'staged');
  await stage(root, target);
  assert.deepEqual((await fs.readdir(target)).sort(), [...PAYLOAD, 'symbols.txt'].sort());
  const { providers, files } = await app.loadPayload(target, true);
  const remote = app.remote(unit);
  const install = settings => app.install(remote, providers, files, quiet, () => {}, settings);
  return { root, directory: unit.path(DIRECTORY), unit, remote, install, files };
}

test('seven files in its own folder, its own reader copy and no reader launch', async t => {
  const { directory, unit, install, files, remote } = await setup(t);
  assert.equal(app.fileCount, 7);
  assert.notEqual(DIRECTORY, PERFORMANCE);
  // no table chosen: no channels file, so the page asks for nothing
  await install();
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed'].sort());
  const written = name => fs.readFile(join(directory, name), 'utf8');
  await install({ dids: { '12': 'MEVD1724' } });
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed', 'channels', 'channels.sgbd'].sort());
  assert.equal(await written('channels'), PETROL);
  assert.equal(await written('channels.sgbd'), '{"12":"MEVD1724"}\n');
  await install({ dids: { '12': 'D72N47A0' } });
  assert.equal(await written('channels'), DIESEL);
  // four bytes and eight cylinders
  await install({ dids: { '12': 'MSD85L6' } });
  assert.match(await written('channels'), /^12 4A30 4 .*\n12 4A46 4 /);
  // a V8 with two engine units: cylinders 5 to 8 are asked from the second one
  await install({ dids: { '12': 'S63TU_R0' } });
  assert.deepEqual((await written('channels')).split('\n').slice(0, 8).map(line => line.slice(0, 7)),
    ['12 4A30', '12 4A35', '12 4A32', '12 4A34', '13 4A30', '13 4A32', '13 4A35', '13 4A34']);
  // a unit that names no cylinder for sure is not offered
  const offered = app.settingsFields[0].options.map(option => option.value);
  assert.equal(offered.length, 19);
  assert.ok(!['MSD87_R0', 'DME8FF_R', 'DME_BX8'].some(table => offered.includes(table)));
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
    [LIBRARY, Buffer.from(good[LIBRARY].toString('latin1').replace('cylinder-balance', 'boost-sport'), 'latin1')],
    edited(MANIFEST, '<id>232</id>', '<id>216</id>'),
    edited(XML, 'text="Cylinder balance"', 'text="Performance"'),
    edited(XML, 'imageId="55002"', 'imageId="55009"'),
    [TEXTS, zip({ 'de.txt': '100000=de\n1=Performance\n2=Boost\n' })],
    [IMAGES, zip({ '55000.png': '' })],
  ];
  for (const [name, data] of wrong) {
    files[name] = data;
    await assert.rejects(install(), /is not a Cylinder balance file|is damaged/);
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
