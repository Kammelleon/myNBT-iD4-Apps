// SPDX-License-Identifier: GPL-3.0-only
// the car's own Wi-Fi: read from the head unit, shown as a QR code, and never written to the log
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { dirname, join, resolve } = require('node:path');
const { test } = require('node:test');

const handlers = new Map();
require.cache[require.resolve('electron')] = { loaded: true, exports: { ipcMain: { handle: (name, fn) => handlers.set(name, fn) } } };
const { registerHandlers } = require('#main/ipc');
const { sessionLog } = require('#main/session-log');
const { joinText, wifiCode } = require('#main/wifi-code');
const { KEPT, RUNNING, SSH_CHOICE, readWifi } = require('#nbt/phone/wifi');
const { connect: connectDemo } = require('#tools/demo/head-unit');
const { FakeHeadUnit } = require('#tools/fake-head-unit');

const record = (name, password) => `ssid ${name}\npassphrase ${password}\nchannel 36\nbssid 00:11:22:33:44:55\n`;

async function headUnit(t) {
  const root = await fs.mkdtemp(join(tmpdir(), 'car-wifi-'));
  t.after(() => fs.rm(root, { recursive: true, force: true }));
  const unit = new FakeHeadUnit(join(root, 'nbt'));
  await unit.seed();
  const write = async (path, text) => {
    await fs.mkdir(dirname(unit.path(path)), { recursive: true });
    await fs.writeFile(unit.path(path), text);
  };
  return { root, unit, write };
}

test('a head unit without a Wi-Fi of its own', async t => {
  const { unit, write } = await headUnit(t);
  assert.equal(await readWifi(unit), null);
  await write(KEPT, 'ssid \npassphrase \n');
  assert.equal(await readWifi(unit), null);
});

test('the running network counts before the kept one', async t => {
  const { unit, write } = await headUnit(t);
  await write(KEPT, record('BMW old', 'oldpassword'));
  const network = { address: '192.168.105.1', port: 8000 };
  assert.deepEqual(await readWifi(unit), { ...network, name: 'BMW old', password: 'oldpassword', on: false, ssh: false });
  await write(RUNNING, record('BMW 12345', 'pass word:;1'));
  await write(SSH_CHOICE, '');
  assert.deepEqual(await readWifi(unit), { ...network, name: 'BMW 12345', password: 'pass word:;1', on: true, ssh: true });
  for (const command of unit.sent) assert.match(command, /^(cat|test -e) '[^']+'$/);
});

test('characters with a meaning in the code are escaped', () => {
  assert.equal(joinText({ name: 'My "car"', password: 'a;b,c:d\\e' }),
    'WIFI:T:WPA;S:My \\"car\\";P:a\\;b\\,c\\:d\\\\e;;');
});

test('the code is a square that also holds the longest name and password', () => {
  for (const network of [{ name: 'BMW 12345', password: 'abcdefgh23456789' }, { name: ';'.repeat(32), password: ':'.repeat(63) }]) {
    const rows = wifiCode(network);
    assert.equal((rows.length - 17) % 4, 0);
    for (const row of rows) assert.match(row, new RegExp(`^[01]{${rows.length}}$`));
    for (const corner of [rows[0].slice(0, 7), rows[0].slice(-7), rows.at(-1).slice(0, 7)]) assert.equal(corner, '1111111');
  }
});

test('the window gets it, the log does not', async t => {
  const { root, unit, write } = await headUnit(t);
  await write(RUNNING, record('BMW 12345', 'secretpassword'));
  const journal = sessionLog({ folders: [join(root, 'logs')] });
  const lines = [];
  registerHandlers({ root: resolve(__dirname, '../..'), payload: 'payload', userData: root, apps: new Map(), downloads: {},
    adapters: () => [], journal,
    connectHeadUnit: async (...args) => {
      const demo = await connectDemo(...args);
      return { ...demo, close() {}, execute: (command, how) => (/^(cat|test -e) /.test(command) ? unit : demo).execute(command, how) };
    } });
  const frame = {};
  const call = (name, args) => handlers.get('installer:' + name)({ senderFrame: frame, sender: { mainFrame: frame,
    send: (_name, line) => lines.push(JSON.stringify(line)), isDestroyed: () => false } }, args);
  assert.match((await call('wifi')).error, /Connect to the head unit first/);
  await call('connect', { host: '169.254.199.99', port: 22, user: 'root', password: 'test-password' });
  const { value } = await call('wifi');
  assert.deepEqual([value.name, value.password, value.on, value.ssh], ['BMW 12345', 'secretpassword', true, false]);
  assert.deepEqual(value.code, wifiCode(value));
  const saved = await fs.readFile(journal.path, 'utf8');
  assert.match(saved, /< wifi done/);
  for (const text of [saved, ...lines]) assert.doesNotMatch(text, /secretpassword|BMW 12345/);
});
