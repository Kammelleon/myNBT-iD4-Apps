// SPDX-License-Identifier: GPL-3.0-only
// check the phone app registry and read-only package status
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join, resolve } = require('node:path');
const { test } = require('node:test');
const { fileURLToPath } = require('node:url');
const { discoverApps } = require('#main/apps');
const { RT, PLUGIN, SLOT_FILE, SLOT_INFO, REQUIRED } = require('#nbt/phone/paths');
const { refused, readsOnly } = require('#nbt/phone/command-safety');

const ROOT = resolve(__dirname, '../..');
const apps = discoverApps(ROOT);
const phone = apps.get('android-auto-and-carplay');
const quiet = () => {};

test('Android Auto and CarPlay are one app with one package and a preview card', async () => {
  assert.equal(phone.name, 'Android Auto and CarPlay');
  assert.equal(phone.payloadFolder, 'phone');
  assert.ok(!apps.has('carplay') && !apps.has('android-auto'));
  for (const method of ['remote', 'loadPackage', 'install', 'uninstall', 'status', 'saveLogs']) {
    assert.equal(typeof phone[method], 'function');
  }
  assert.deepEqual(phone.releases, { repository: 'valinet/nbt-aacp', asset: '-python.zip' });
  const png = await fs.readFile(fileURLToPath(phone.image));
  assert.equal(png.toString('ascii', 12, 16), 'IHDR');
  assert.equal(png.readUInt32BE(16), 1280);
  assert.equal(png.readUInt32BE(20), 480);
});

function scripted(answers, commands) {
  return phone.remote({
    async execute(command, { stdin, check }) {
      assert.equal(refused(command), null);
      assert.ok(readsOnly(command), command);
      assert.equal(stdin.length, 0);
      assert.equal(check, false);
      commands.push(command);
      const [code, data] = answers.shift();
      return { code, stdout: Buffer.from(data), stderr: Buffer.alloc(0) };
    },
  });
}

test('phone status reads the loader, selected version and running slot without writes', async () => {
  const commands = [];
  const complete = [[0, ''], [0, 'running=a\nselected=a\n'], [0, '\x1fb\n'], [0, 'sample-version\n'], [0, ''],
    [1, ''], [0, '1 1\n'], [1, '']];
  assert.deepEqual(await phone.status(scripted(complete, commands), quiet), { installed: true, selected: 'b',
    running: 'a', version: 'sample-version', flags: { armed: true, disabled: false, idle: false } });
  assert.deepEqual(commands, [
    `test -d '${PLUGIN}' && test -f '${PLUGIN}/libNbtAndroidAuto.so' && ` +
      `test -f '${PLUGIN}/NbtAndroidAuto.manifest' && test -d '${RT}'`,
    `cat '${SLOT_INFO}'`, `cat '${SLOT_FILE}'`, `cat '${RT}/slot-b/version'`,
    [...REQUIRED.map(name => `test -f '${RT}/slot-b/${name}'`), `test ! -e '${RT}/slot-b/installing'`].join(' && '),
    `test -e '${RT}/disabled'`, `cat '${RT}/boot.guard'`, `cat '/fs/ram3/nbt-aa-guard'`,
  ]);
  const absent = [[1, ''], [1, ''], [1, ''], [1, ''], [1, '']];
  assert.deepEqual(await phone.status(scripted(absent, []), quiet), { installed: false, selected: 'a',
    running: null, version: null, flags: { armed: false, disabled: false, idle: false } });
});

test('phone status shows a half-removed package as incomplete and a turned-off one as disabled', async () => {
  const commands = [];
  const partial = [[1, ''], [0, ''], [1, ''], [1, ''], [1, '']];
  const state = await phone.status(scripted(partial, commands), quiet);
  assert.deepEqual([state.installed, state.flags], [true, { armed: false, disabled: false, idle: false }]);
  assert.equal(commands[1], `test -e '${PLUGIN}' -o -e '${RT}'`);
  const off = [[0, ''], [0, 'running=disabled\n'], [0, 'a\n'], [0, 'v1\n'], [0, ''], [0, '']];
  const turnedOff = await phone.status(scripted(off, []), quiet);
  assert.deepEqual([turnedOff.installed, turnedOff.flags], [true, { armed: true, disabled: true, idle: false }]);
  const guarded = [[0, ''], [0, 'running=a\n'], [0, 'a\n'], [0, 'v1\n'], [0, ''], [1, ''], [0, '0 2\n'], [0, '']];
  const leftover = [...guarded.slice(0, -1), [1, ''], [1, '']];
  assert.deepEqual((await phone.status(scripted(leftover, []), quiet)).flags, { armed: true, disabled: false, idle: false });
  assert.equal((await phone.status(scripted(guarded, []), quiet)).flags.disabled, true);
  const locked = [[0, ''], [0, 'running=a\n'], [0, 'a\n'], [0, 'v1\n'], [1, '']];
  assert.deepEqual((await phone.status(scripted(locked, []), quiet)).flags, { armed: false, disabled: false, idle: false });
  // installed again since, or kept off by a USB stick: the disabled file is not there
  const again = [[0, ''], [0, 'running=disabled\n'], [0, 'a\n'], [0, 'v1\n'], [0, ''], [1, ''], [1, '']];
  assert.deepEqual((await phone.status(scripted(again, []), quiet)).flags, { armed: true, disabled: false, idle: true });
  const blocked = [[0, ''], [0, 'running=none\nselected=a\n'], [0, 'a\n'], [0, 'v1\n'], [0, ''], [1, ''], [1, ''], [1, '']];
  const repaired = [...blocked.slice(0, 7), [0, ''], [0, '']];
  assert.deepEqual((await phone.status(scripted(repaired, []), quiet)).flags, { armed: true, disabled: false, idle: true });
  assert.deepEqual((await phone.status(scripted(blocked, []), quiet)).flags,
    { armed: true, disabled: false, idle: true, rejected: true });
  const skipped = [[0, ''], [0, 'running=a\n'], [0, 'a\n'], [0, 'v1\n'], [0, ''], [1, ''], [0, '0 1\n'], [0, 'blocked\n']];
  assert.deepEqual((await phone.status(scripted(skipped, []), quiet)).flags, { armed: true, disabled: false, idle: true });
});

test('phone status names a package without slots, as JayJay installs it, an older package', async () => {
  const commands = [];
  const flat = [[0, ''], [1, ''], [1, ''], [1, ''], [1, ''], [0, ''], [0, '2026.12.05.2\n']];
  const state = await phone.status(scripted(flat, commands), quiet);
  assert.deepEqual([state.installed, state.version, state.flags],
    [true, '2026.12.05.2', { armed: false, disabled: false, idle: false, older: true }]);
  assert.equal(commands[5], `test ! -e '${RT}/slot-a' && test ! -e '${RT}/slot-b' && test -f '${RT}/native_service'`);
  // a slot folder left by an install that stopped half way is not an older package
  const half = [[0, ''], [1, ''], [1, ''], [1, ''], [1, ''], [1, '']];
  assert.deepEqual((await phone.status(scripted(half, []), quiet)).flags, { armed: false, disabled: false, idle: false });
});

test('phone remote refuses a command before reaching the transport', async () => {
  const remote = phone.remote({ execute() { assert.fail('transport was reached'); } });
  await assert.rejects(remote.run(`rm -rf '${RT}/slot-a/..'`), /Refused.*'\.\.' in/);
  assert.throws(() => remote.read(`touch '${RT}/file'`), /Expected a read-only command/);
});

test('every apps/<id>/app.json names a preview and a license, and an app without an installer is not offered', async () => {
  const root = resolve(__dirname, '../..');
  const apps = discoverApps(root);
  for (const id of ['boost-and-torque', 'boost-sport', 'acceleration-timer', 'trip-and-fuel', 'g-force',
                    'engine-temperatures', 'tuning-health', 'particulate-filter', 'xdrive', 'my-dash', 'mhd', 'battery',
                    'cylinder-balance', 'oil-pressure', 'trip-cost', 'modo-sovietico',
                    'android-auto-and-carplay']) {
    const entry = JSON.parse(await fs.readFile(join(root, 'apps', id, 'app.json'), 'utf8'));
    for (const field of ['name', 'description', 'image', 'license']) assert.equal(typeof entry[field], 'string', id + ' ' + field);
    await fs.access(join(root, 'apps', id, 'LICENSE.md'));
    assert.equal(apps.has(id), Boolean(entry.installer), id);
  }
});

// iDrive registers a page by the id in its manifest; two apps with one id cannot both run
test('every page app has its own connector id', async () => {
  const root = resolve(__dirname, '../..');
  const seen = new Map();
  for (const id of await fs.readdir(join(root, 'apps'))) {
    for (const folder of ['page', 'panel']) {
      const files = await fs.readdir(join(root, 'apps', id, folder)).catch(() => []);
      for (const file of files.filter(name => name.endsWith('.manifest'))) {
        const ids = [...(await fs.readFile(join(root, 'apps', id, folder, file), 'utf8')).matchAll(/<id>(\d+)<\/id>/g)];
        assert.equal(ids.length, 1, file);
        const etch = ids[0][1];
        assert.ok(!seen.has(etch), file + ' and ' + seen.get(etch) + ' share id ' + etch);
        seen.set(etch, file);
      }
    }
  }
  assert.ok(seen.size >= 8, [...seen.values()].join(', '));
});
