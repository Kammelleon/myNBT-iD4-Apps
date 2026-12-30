// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the Particulate filter package using the Apps Manager filesystem transport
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
const channels = require('../channels');
const IMAGES = 'ParticulateFilter_ALL_Images.zip';
const TEXTS = 'ParticulateFilter_ALL_Texts.zip';
const XML = 'ParticulateFilter.xml';
const library = (imports = ['app_export', 'core_export']) => Buffer.concat([elf(['pluginAppInfo'], imports),
  Buffer.from('ParticulateFilter\0/fs/ram3/particulate-filter-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]);

const styles = {
  classic: { model: 33, image: 55007, ranges: [[55000, 55072]] },
  basic: { model: 209, image: 55042,
    ranges: [[55000, 55012], [55016, 55095], [55100, 55181], [55190, 55231], [55240, 55278], [55280, 55345]] },
  gauges: { model: 210, image: 55178, ranges: [[55000, 55012], [55016, 55047], [55070, 55117], [55120, 55157],
    [55170, 55233], [55250, 55313], [55320, 55360]] },
  bars: { model: 210, image: 55180, ranges: [[55000, 55012], [55016, 55063], [55070, 55117], [55120, 55157],
    [55170, 55170], [55180, 55251]] },
};
// the lines of a diesel's channels file, in the order of the reader table
const DIESEL = '12 467E 4 1 1 0 0 list\n12 44C2 1 1 1 0 0 list\n12 44BE 2 0.015259 1 0 0 list\n' +
  '12 44EF 2 0.031281 1 -50 0 list\n12 44F8 2 0.045777 1 -1000 0 list\n12 44BF 4 1 1 0 0 list\n' +
  '12 44C7 2 1 1 0 0 list\n12 44B8 2 1 1 0 0 list\n' +
  ['44D1', '44D2', '44D3', '44D4', '44D5'].map(did => '12 ' + did + ' 4 1 1 0 0 list\n').join('') +
  ['5372', '44BB', '0404'].map(did => '12 ' + did + ' 0 1 1 0 0\n').join('');

async function setup(t, style = 'gauges') {
  const { model, image, ranges } = styles[style];
  const root = await fs.mkdtemp(join(tmpdir(), 'particulate-filter-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  await fs.writeFile(join(root, TEXTS), zip({ 'de.txt': '100000=de\n1=Particulate filter\n2=Particulate filter\n' }));
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  const classic = style === 'classic';
  const base = classic ? 31 : 200;
  await fs.writeFile(join(root, XML), '<pluginApps><pluginApp text="Particulate filter">' +
    (classic ? '<hmiState id="10"/>' : '') +
    `<imageIdModel id="${base}" imageId="55000"/>` +
    `<imageIdModel id="${model}" imageId="${image}"/>` +
    `<image id="${base + 100}" model="${base}"></image></pluginApp></pluginApps>`);
  const images = {};
  for (const [first, last] of ranges) {
    for (let id = first; id <= last; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  }
  await fs.writeFile(join(root, IMAGES), zip(images));
  await fs.writeFile(join(root, 'nbt_sport'), helper('particulate-filter'));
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
    const error = style === 'classic' ? /is not a Particulate filter file/ : /is damaged/;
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
  await install({ dids: { '12': 'D72N47A0' } });
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed', 'channels', 'channels.sgbd'].sort());
  assert.equal(await written('channels'), DIESEL);
  assert.equal(await written('channels.sgbd'), '{"12":"D72N47A0"}\n');
  // the B57 answers without the temporary list
  await install({ dids: { '12': 'D83BX7C0' } });
  assert.match(await written('channels'), /^12 467E 4 1 1 0 0\n12 44C2 1 1 1 0 0\n12 44BE 2 0\.01525902 1 0 0\n/);
  // a petrol engine has no such filter: it is not offered, and a table chosen past the window is refused
  assert.ok(app.settingsFields[0].options.every(option => !/^(M|N|DME)/.test(option.value)));
  await assert.rejects(install({ dids: { '12': 'MEVD172' } }), /none of the app's values/);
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
    [LIBRARY, Buffer.from(good[LIBRARY].toString('latin1').replace('particulate-filter', 'boost-sport'), 'latin1')],
    edited(MANIFEST, '<id>228</id>', '<id>216</id>'),
    edited(XML, 'text="Particulate filter"', 'text="Performance"'),
    edited(XML, 'imageId="55178"', 'imageId="55013"'),
    [TEXTS, zip({ 'de.txt': '100000=de\n1=Performance\n2=Boost\n' })],
    [IMAGES, zip({ '55000.png': '' })],
  ];
  for (const [name, data] of wrong) {
    files[name] = data;
    await assert.rejects(install(), /is not a Particulate filter file|is damaged/);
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

test('a diesel table writes the popup\'s three channels, nothing is written without one', () => {
  const lines = channels.prepare({ 12: 'D72N47A0' }).toString().split('\n');
  assert.deepEqual(lines.slice(13), ['12 5372 0 1 1 0 0', '12 44BB 0 1 1 0 0', '12 0404 0 1 1 0 0', '']);
  assert.equal(channels.prepare({ 12: '' }), null);
});

test('only the Particulate Filter app carries the regeneration popup', async () => {
  const apps = join(__dirname, '../../..');
  const carries = [];
  for (const name of await fs.readdir(apps, { recursive: true })) {
    if (!/\.(cpp|hpp|h|py|js)$/.test(name) || /test/.test(name)) continue;
    const text = await fs.readFile(join(apps, name), 'utf8');
    if (/regeneration_notice|REGENERATION_/.test(text)) carries.push(name.split(/[\\/]/)[0]);
  }
  assert.deepEqual([...new Set(carries)], ['particulate-filter']);
});
