// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the Modo Sovietico package using the Apps Manager filesystem transport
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
const IMAGES = 'ModoSovietico_ALL_Images.zip';
const TEXTS = 'ModoSovietico_ALL_Texts.zip';
const XML = 'ModoSovietico.xml';
const library = (imports = ['app_export', 'core_export']) => Buffer.concat([elf(['pluginAppInfo'], imports),
  Buffer.from('ModoSovietico\0/fs/ram3/modo-sovietico-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]);

const shared = [[55000, 55007], [55080, 55128], [55130, 55178], [55200, 55446], [55450, 55667], [55670, 55887],
  [55900, 55936], [55980, 56081], [56090, 56127], [56130, 56166], [56210, 56214]];
const styles = {
  classic: { model: 32, image: 55111, ranges: [[55000, 55222]] },
  basic: { model: 34, image: 56300, ranges: [...shared, [56170, 56206], [56300, 56363]] },
  gauges: { model: 34, image: 56400, ranges: [...shared, [56400, 56463]] },
  bars: { model: 34, image: 56500, ranges: [...shared, [56500, 56563]] },
};

// the lines of a late N55 and of the early one, whose oil sensor has another DID
const LATE = '12 4205 2 0.078125 1 0 0\n12 4AB0 2 0.0390625 1 0 0\n12 58EF 2 0.0005 1 0 0\n12 4AC4 2 0.0005 1 0 0\n' +
  '12 5889 2 0.00024414 1 0 0\n12 5816 2 0.00024414 1 0 0\n12 580F 1 0.75 1 -48 0\n12 4201 2 0.0390625 1 0 0\n' +
  '12 4425 2 0.1 1 0 1\n12 586F 2 1 1 0 1\n';
const EARLY = LATE.replace('4425', '4408');

async function setup(t, style = 'gauges') {
  const { model, image, ranges } = styles[style];
  const root = await fs.mkdtemp(join(tmpdir(), 'modo-sovietico-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  await fs.writeFile(join(root, TEXTS), zip({ 'de.txt': '100000=de\n1=Modo Sovietico\n2=Modo Sovietico\n' }));
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  await fs.writeFile(join(root, XML), '<pluginApps><pluginApp text="Modo Sovietico">' +
    '<imageIdModel id="31" imageId="55000"/>' +
    (style === 'classic' ? '<hmiState id="10"/>' : '') +
    `<imageIdModel id="${model}" imageId="${image}"/>` +
    '<image id="131" model="31"></image></pluginApp></pluginApps>');
  const images = {};
  for (const [first, last] of ranges) {
    for (let id = first; id <= last; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  }
  await fs.writeFile(join(root, IMAGES), zip(images));
  await fs.writeFile(join(root, 'nbt_sport'), helper('modo-sovietico'));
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
    const error = style === 'classic' ? /is not a Modo Sovietico file/ : /is damaged/;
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
  assert.equal(await written('channels'), LATE);
  assert.equal(await written('channels.sgbd'), '{"12":"MEVD172Y"}\n');
  await install({ dids: { '12': 'MEVD172' } });
  assert.equal(await written('channels'), EARLY);
  // an engine without an oil pressure sensor is not offered, although its table has the other values
  const offered = app.settingsFields[0].options.map(option => option.value).filter(Boolean).sort();
  assert.deepEqual(offered, ['MEVD172', 'MEVD1724', 'MEVD1725', 'MEVD172Y', 'N55_ALP', 'S55']);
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
    [LIBRARY, Buffer.from(good[LIBRARY].toString('latin1').replace('modo-sovietico', 'boost-sport'), 'latin1')],
    edited(MANIFEST, '<id>237</id>', '<id>216</id>'),
    edited(XML, 'text="Modo Sovietico"', 'text="Performance"'),
    edited(XML, 'imageId="56400"', 'imageId="56401"'),
    [TEXTS, zip({ 'de.txt': '100000=de\n1=Performance\n2=Boost\n' })],
    [IMAGES, zip({ '55000.png': '' })],
  ];
  for (const [name, data] of wrong) {
    files[name] = data;
    await assert.rejects(install(), /is not a Modo Sovietico file|is damaged/);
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
