// SPDX-License-Identifier: GPL-3.0-only
// offline tests of the Car Wi-Fi package using the Apps Manager filesystem transport
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { basename, join } = require('node:path');
const { test } = require('node:test');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { elf } = require('#tools/fake-payload');
const { helper, logger, zip } = require('#tools/fake-sport');
const app = require('../descriptor');
const { DIRECTORY, LIBRARY, LOGS, MANIFEST, PAYLOAD } = require('../paths');
const { stage } = require('../stage');
const quiet = () => {};
const png = Buffer.from('89504e470d0a1a0a', 'hex');

async function setup(t) {
  const root = await fs.mkdtemp(join(tmpdir(), 'car-wifi-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  const write = (name, data) => fs.writeFile(join(root, name), data);
  await fs.copyFile(join(__dirname, '../../page', MANIFEST), join(root, MANIFEST));
  await write('CarWifi.xml', '<pluginApps><pluginApp text="Car Wi-Fi"><imageIdModel id="31" imageId="55000"/>' +
    '<raImageModel id="32"/><raDataModel id="40"/><image id="132" model="32"/></pluginApp></pluginApps>');
  await write('CarWifi_ALL_Texts.zip', zip({ 'de.txt': '100000=de\n1=Car Wi-Fi\n2=Car Wi-Fi\n' }));
  await write('CarWifi_ALL_Images.zip', zip({ '55000.png': png }));
  await write('nbt_log', logger());
  await write(LIBRARY, Buffer.concat([elf(['pluginAppInfo'], ['app_export', 'core_export']),
    Buffer.from('CarWifi\0/fs/ram3/car-wifi-want\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0')]));
  await write('symbols.txt', 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n');
  await stage(root, join(root, 'staged'));
  const { providers, files } = await app.loadPayload(join(root, 'staged'), true);
  const remote = app.remote(unit);
  return { root, unit, remote, files, install: () => app.install(remote, providers, files, quiet) };
}

test('installs six files of its own and removes them, without touching the Wi-Fi', async t => {
  const { unit, remote, files, install } = await setup(t);
  assert.equal(app.fileCount, 6);
  await install();
  const directory = unit.path(DIRECTORY);
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed'].sort());
  for (const name of PAYLOAD) assert.deepEqual(await fs.readFile(join(directory, name)), files[name]);
  await app.uninstall(remote, quiet);
  await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
  assert.ok(unit.sent.every(command => !/wifi\.(ap|psk)|nbt-wifi-ap/.test(command)));
});

test('refuses the files of another app before any command', async t => {
  const { unit, files, install } = await setup(t);
  const good = { ...files };
  const edited = (name, from, to) => [name, Buffer.from(good[name].toString('latin1').replace(from, to), 'latin1')];
  for (const [name, data] of [
    edited(LIBRARY, 'car-wifi-want', 'mhd-want'),
    edited(MANIFEST, '<id>235</id>', '<id>229</id>'),
    edited('CarWifi.xml', 'text="Car Wi-Fi"', 'text="MHD"'),
    edited('CarWifi.xml', 'model="32"', 'model="40"'),
    ['CarWifi_ALL_Images.zip', zip({ '55001.png': png })],
  ]) {
    files[name] = data;
    await assert.rejects(install(), /is not a Car Wi-Fi file|is damaged/);
    files[name] = good[name];
  }
  files.nbt_sport = helper('car-wifi');
  await assert.rejects(install(), /Unexpected Sport payload files/);
  assert.deepEqual(unit.sent, []);
});

test('saves its own logs, named as the page names them', async t => {
  const { root, unit, remote } = await setup(t);
  const header = await fs.readFile(join(__dirname, '../../ram_files.h'), 'utf8');
  for (const path of [LOGS.LOG, LOGS.READER]) {
    assert.ok(header.includes('"' + path + '"'));
    await fs.writeFile(unit.path(path), path);
    await app.saveLogs(remote, root, quiet);
    assert.equal(await fs.readFile(join(root, basename(path)), 'utf8'), path);
  }
});
