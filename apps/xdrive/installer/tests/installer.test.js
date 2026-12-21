// SPDX-License-Identifier: GPL-3.0-only
// offline checks for the xDrive payload, folder boundaries and startup flags
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { basename, join } = require('node:path');
const { test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { elf } = require('#tools/fake-payload');
const { helper, logger, zip } = require('#tools/fake-sport');
const app = require('../descriptor');
const { DIRECTORY, LIBRARY, LOGS, MANIFEST, PAYLOAD, managedPath } = require('../paths');
const { COMMAND } = require('../removal');
const { stage } = require('../stage');
const quiet = () => {};
const xml = '<pluginApps><pluginApp text="xDrive"><imageIdModel id="200" imageId="55000"/>' +
  '<image id="300" model="200"></image></pluginApp></pluginApps>';

test('Apps Manager lists xDrive as an app of its own and packages the preview', () => {
  const root = join(__dirname, '../../../..');
  const entry = discoverApps(root).get('xdrive');
  assert.equal(entry.name, 'xDrive');
  assert.match(entry.description, /on and off/i);
  assert.equal(entry.remote, app.remote);
  assert.ok(require(join(root, 'package.json')).build.files.includes(require('../../app.json').image));
});

async function setup(t) {
  const root = await fs.mkdtemp(join(tmpdir(), 'xdrive-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  const library = Buffer.concat([elf(['pluginAppInfo'], ['app_export', 'core_export']),
    Buffer.from('XDrive\0xdrive-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]);
  const images = {};
  for (let id = 55000; id <= 55002; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  await fs.writeFile(join(root, 'XDrive.xml'), xml);
  await fs.writeFile(join(root, 'XDrive_ALL_Texts.zip'), zip({ 'de.txt': '100000=de\n1=xDrive\n2=xDrive\n' }));
  await fs.writeFile(join(root, 'XDrive_ALL_Images.zip'), zip(images));
  await fs.writeFile(join(root, 'nbt_sport'), helper('xdrive'));
  await fs.writeFile(join(root, 'nbt_log'), logger());
  await fs.writeFile(join(root, 'nbt_xdrive'), helper('', '/fs/ram3/xdrive-outcome\0'));
  await fs.writeFile(join(root, LIBRARY), library);
  await fs.writeFile(join(root, 'symbols.txt'), 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n');
  const target = join(root, 'staged');
  await stage(root, target);
  assert.deepEqual((await fs.readdir(target)).sort(), [...PAYLOAD, 'symbols.txt'].sort());
  const { providers, files } = await app.loadPayload(target, true);
  const remote = app.remote(unit);
  const install = () => app.install(remote, providers, files, quiet);
  return { root, directory: unit.path(DIRECTORY), unit, remote, install, files, providers };
}

test('xDrive installs only its own page and programs, and runs none of them', async t => {
  const { directory, unit, install, files, remote } = await setup(t);
  assert.equal(DIRECTORY, '/var/opt/hmi/data/rw/Plugins/XDrive');
  assert.equal(app.fileCount, 8);
  assert.deepEqual(app.settingsFields.map(field => field.key), ['units']);
  assert.equal((await app.status(remote, quiet)).installed, false);
  assert.ok(unit.sent.length && unit.sent.every(command => command.startsWith('test ')));
  await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
  await install();
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed'].sort());
  for (const name of PAYLOAD) assert.deepEqual(await fs.readFile(join(directory, name)), files[name]);
  assert.ok(unit.sent.some(c => c.startsWith("chmod 0755 '" + managedPath('nbt_sport') + ".tmp'")));
  assert.ok(unit.sent.every(c => !/--once|LD_LIBRARY_PATH|NbtXDrive|BoostSport|nbt_xdrive o/.test(c)));
  await assert.rejects(remote.run("rm -f '/var/opt/hmi/data/rw/Plugins/NbtXDrive/armed'"), /outside/);
  await app.uninstall(remote, quiet);
  await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
});

test('a damaged page, extra executable or another reader stops installation before connecting', async t => {
  const { unit, install, files } = await setup(t);
  const good = { ...files };
  const wrong = [
    [LIBRARY, Buffer.from(files[LIBRARY].toString('latin1').replace('xdrive-want', 'other-want'), 'latin1')],
    [MANIFEST, Buffer.from(files[MANIFEST].toString().replace('<id>227</id>', '<id>224</id>'))],
    ['XDrive.xml', Buffer.from(xml.replace('model="200"', 'model="201"'))],
    ['XDrive_ALL_Texts.zip', zip({ 'de.txt': '100000=de\n1=G-Force\n' })],
    ['XDrive_ALL_Images.zip', zip({ '55000.png': '' })],
  ];
  for (const [name, data] of wrong) {
    files[name] = data;
    await assert.rejects(install(), /is not an xDrive file|is damaged/);
    files[name] = good[name];
  }
  files.nbt_sport = helper('g-force');
  await assert.rejects(install(), /Invalid nbt_sport: wrong helper/);
  files.nbt_sport = good.nbt_sport;
  files.nbt_xdrive = helper('', 'something else\0');
  await assert.rejects(install(), /Invalid nbt_xdrive: wrong helper/);
  files.nbt_xdrive = good.nbt_xdrive;
  files.extra = helper('xdrive');
  await assert.rejects(install(), /Unexpected Sport payload files/);
  assert.deepEqual(unit.sent, []);
});

test('a failed visit cannot mark xDrive proven and reinstall clears stale flags', async t => {
  const { directory, remote, install } = await setup(t);
  await install();
  for (const flag of ['proven', 'active']) await fs.writeFile(join(directory, flag), '1');
  assert.equal((await app.status(remote, quiet)).proven, false);
  await fs.writeFile(join(directory, 'disabled'), '1');
  assert.equal((await app.status(remote, quiet)).flags.disabled, true);
  await install();
  const { flags, proven } = await app.status(remote, quiet);
  assert.equal(flags.armed, true);
  assert.equal(proven || flags.active || flags.proven || flags.disabled, false);
});

test('xDrive saves its own logs and shares the reader lock', async t => {
  const { root, remote, unit } = await setup(t);
  const header = await fs.readFile(join(__dirname, '../../ram_files.h'), 'utf8');
  assert.ok(header.includes('"/fs/ram3/boost-and-torque-reader.lock"'));
  for (const path of [LOGS.LOG, LOGS.READER]) {
    assert.ok(header.includes('"' + path + '"'));
    await fs.writeFile(unit.path(path), path);
    await app.saveLogs(remote, root, quiet);
    assert.equal(await fs.readFile(join(root, basename(path)), 'utf8'), path);
  }
  await assert.rejects(remote.readLog('/fs/ram3/boost-sport-page.log'), /outside/);
});

test('the units chosen at install stay on the NBT and a change made there is what the window shows next', async t => {
  const { directory, remote, files, providers } = await setup(t);
  const install = units => app.install(remote, providers, files, quiet, () => {}, { dids: { units } });
  await install('imperial');
  assert.equal(await fs.readFile(join(directory, 'units'), 'latin1'), 'imperial\n');
  assert.equal((await app.status(remote, quiet)).dids.units, 'imperial');
  await fs.writeFile(join(directory, 'units'), 'metric\n');
  assert.equal((await app.status(remote, quiet)).dids.units, 'metric');
  await app.install(remote, providers, files, quiet);
  assert.equal(await fs.readFile(join(directory, 'units'), 'latin1'), 'metric\n');
  await assert.rejects(install('furlongs'), /Unknown units/);
  await app.uninstall(remote, quiet);
  await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
});

test('xDrive stays installed while it is off, and an answer that is missing holds the removal back once', async t => {
  const { directory, unit, remote, install } = await setup(t);
  const execute = unit.execute.bind(unit);
  const lines = [];
  let answer;
  unit.execute = (command, options) => command === COMMAND ?
    typeof answer === 'function' ? answer() : answer : execute(command, options);
  const remove = () => app.beforeRemoval(remote, line => lines.push(line));
  const record = (raw, refused = 0) => ({ code: 0, stdout: Buffer.from(`S3 ${refused} 0 0 0 0 0 0 ${refused ? 0 : 900} ${raw} 0 0\n`) });
  // nothing to ask before the switching program is there
  await remove();
  assert.deepEqual(lines, []);
  await install();
  answer = record(1);
  await remove();
  answer = record(0);
  for (let i = 0; i < 2; ++i) await assert.rejects(remove(), /xDrive is off\. Switch it on in Vehicle information > xDrive/);
  answer = { code: 7, stdout: Buffer.alloc(0), stderr: Buffer.from('nbt_sport reader lock_failed\n') };
  for (let i = 0; i < 2; ++i) await assert.rejects(remove(), /Close it in iDrive/);
  for (const silent of [record(0, 8), { code: 8, stdout: Buffer.alloc(0) }, record(2), { code: 0, stdout: Buffer.from('S3 0 1 1\n') }]) {
    answer = silent;
    await assert.rejects(remove(), /Turn the ignition on and uninstall again/);
    await remove();
  }
  // Off takes back what a missing answer allowed
  answer = { code: 8, stdout: Buffer.alloc(0) };
  await assert.rejects(remove(), /Turn the ignition on/);
  answer = record(0);
  await assert.rejects(remove(), /xDrive is off/);
  answer = record(0, 8);
  await assert.rejects(remove(), /Turn the ignition on/);
  // so does an attempt that broke off
  answer = async () => { throw new Error('Timeout'); };
  await assert.rejects(remove(), /Timeout/);
  answer = record(0, 8);
  await assert.rejects(remove(), /Turn the ignition on/);
  assert.ok(lines.includes('nbt_sport: nbt_sport reader lock_failed'));
  await fs.access(join(directory, MANIFEST));
});
