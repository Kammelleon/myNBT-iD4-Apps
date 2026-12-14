// SPDX-License-Identifier: GPL-3.0-only
// check the phone app registry and read-only package status
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join, resolve } = require('node:path');
const { createHash } = require('node:crypto');
const { test } = require('node:test');
const { fileURLToPath } = require('node:url');
const { discoverApps } = require('#main/apps');
const { RT, PLUGIN, SLOT_FILE, SLOT_INFO, SLOT_FILES, RT_FILES, REQUIRED } = require('#nbt/phone/paths');
const { refused, readsOnly } = require('#nbt/phone/command-safety');

const ROOT = resolve(__dirname, '../..');
const apps = discoverApps(ROOT);
const phone = apps.get('android-auto-and-carplay');
const quiet = () => {};

test('Android Auto and CarPlay are one app with one package and a preview card', async () => {
  assert.equal(phone.name, 'Android Auto and CarPlay');
  assert.equal(phone.payloadFolder, 'phone');
  assert.ok(!apps.has('carplay') && !apps.has('android-auto'));
  for (const method of ['remote', 'loadPayload', 'install', 'uninstall', 'status', 'saveLogs', 'fileCount']) {
    assert.equal(typeof phone[method], 'function');
  }
  assert.equal(phone.fileCount(join(ROOT, 'build', 'missing-phone-payload')), 0);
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
  const off = [[0, ''], [0, 'running=disabled\n'], [0, 'a\n'], [0, 'v1\n'], [0, '']];
  const turnedOff = await phone.status(scripted(off, []), quiet);
  assert.deepEqual([turnedOff.installed, turnedOff.flags], [true, { armed: true, disabled: true, idle: false }]);
  const guarded = [[0, ''], [0, 'running=a\n'], [0, 'a\n'], [0, 'v1\n'], [0, ''], [1, ''], [0, '0 2\n']];
  assert.equal((await phone.status(scripted(guarded, []), quiet)).flags.disabled, true);
  const locked = [[0, ''], [0, 'running=a\n'], [0, 'a\n'], [0, 'v1\n'], [1, '']];
  assert.deepEqual((await phone.status(scripted(locked, []), quiet)).flags, { armed: false, disabled: false, idle: false });
  const blocked = [[0, ''], [0, 'running=none\nselected=a\n'], [0, 'a\n'], [0, 'v1\n'], [0, ''], [1, ''], [1, '']];
  assert.deepEqual((await phone.status(scripted(blocked, []), quiet)).flags,
    { armed: true, disabled: false, idle: true, rejected: true });
  const skipped = [[0, ''], [0, 'running=a\n'], [0, 'a\n'], [0, 'v1\n'], [0, ''], [1, ''], [0, '0 1\n'], [0, 'blocked\n']];
  assert.deepEqual((await phone.status(scripted(skipped, []), quiet)).flags, { armed: true, disabled: false, idle: true });
});

test('a phone payload without the loader pair or with odd targets is refused before any command', async t => {
  const directory = await fs.mkdtemp(join(ROOT, 'build', 'phone-payload-'));
  t.after(() => fs.rm(directory, { force: true, recursive: true }));
  const file = (source, target, data = 'x') => ({ source, target, mode: '644', data });
  const good = [...REQUIRED.map(name => file('slot/' + name, '{slot}/' + name)),
    file('plugin/loader', PLUGIN + '/libNbtAndroidAuto.so'), file('plugin/manifest', PLUGIN + '/NbtAndroidAuto.manifest'),
    file('rt/icon', RT + '/carplay.oem-icon.png')];
  async function load(entries) {
    for (const { source, data } of entries) {
      await fs.mkdir(join(directory, source, '..'), { recursive: true });
      await fs.writeFile(join(directory, source), data);
    }
    const files = entries.map(({ source, target, mode, data }) => ({ source, target, mode, size: data.length,
      sha256: createHash('sha256').update(data).digest('hex') }));
    await fs.writeFile(join(directory, 'manifest.json'), JSON.stringify({ layout: 'slots', version: 'v', files }));
    return phone.loadPayload(directory);
  }
  assert.equal((await load(good)).files.length, good.length);
  await assert.rejects(load(good.filter(({ target }) => !target.endsWith('nbt_carplay'))), /missing \{slot\}\/nbt_carplay/);
  await assert.rejects(load(good.filter(({ target }) => !target.endsWith('.manifest'))), /missing .*\.manifest/);
  await assert.rejects(load(good.filter(({ target }) => !target.endsWith('oneplus_native'))), /missing .*oneplus_native/);
  await assert.rejects(load([...good, file('rt/s', RT + '/slot-b')]), /Invalid payload target/);
  await assert.rejects(load([...good, file('slot/v', '{slot}/vid.dpi')]), /Invalid payload target/);
  await assert.rejects(load([...good, file('slot/x', '{slot}/sub/x')]), /Invalid payload target/);
  await assert.rejects(load([...good, file('slot/y', RT + '/slot-a/native_service')]), /Invalid payload target/);
  await assert.rejects(load([...good, file('slot/z', '{slot}/proven')]), /Invalid payload target/);
  await assert.rejects(load([...good, file('slot/e', '{slot}/empty', '')]), /Invalid payload target/);
  await assert.rejects(load([...good, file('slot/d', '{slot}/boot.sh')]), /listed twice/);
});

test('phone remote refuses a command before reaching the transport', async () => {
  const remote = phone.remote({ execute() { assert.fail('transport was reached'); } });
  await assert.rejects(remote.run(`rm -rf '${RT}/slot-a/..'`), /Refused.*'\.\.' in/);
  assert.throws(() => remote.read(`touch '${RT}/file'`), /Expected a read-only command/);
});

test('the Apps Manager accepts exactly the files make_payload.py can produce', async () => {
  const source = await fs.readFile(join(ROOT, 'apps', 'android-auto-and-carplay', 'python-installer', 'make_payload.py'), 'utf8');
  const slot = [...new Set([...source.matchAll(/SLOT \+ '\/([^']+)'/g)].map(([, name]) => name))].sort();
  const runtime = [...source.matchAll(/RT \+ '\/([^']+)'/g)].map(([, name]) => name);
  assert.deepEqual([...SLOT_FILES].sort(), slot);
  assert.deepEqual(RT_FILES, runtime);
  const fixed = source.slice(source.indexOf('\nFILES = ['), source.indexOf('\n]', source.indexOf('\nFILES = [')));
  const always = [...fixed.matchAll(/SLOT \+ '\/([^']+)'/g)].map(([, name]) => name);
  assert.deepEqual(REQUIRED.filter(name => always.includes(name)), always);
  assert.deepEqual(REQUIRED.filter(name => !always.includes(name)), ['nbt_carplay', 'nbt_decoder']);
});

test('every apps/<id>/app.json names a preview and a license, and an app without an installer is not offered', async () => {
  const root = resolve(__dirname, '../..');
  const apps = discoverApps(root);
  for (const id of ['boost-and-torque', 'boost-sport', 'acceleration-timer', 'trip-and-fuel', 'g-force',
                    'android-auto-and-carplay']) {
    const entry = JSON.parse(await fs.readFile(join(root, 'apps', id, 'app.json'), 'utf8'));
    for (const field of ['name', 'description', 'image', 'license']) assert.equal(typeof entry[field], 'string', id + ' ' + field);
    await fs.access(join(root, 'apps', id, 'LICENSE.md'));
    assert.equal(apps.has(id), Boolean(entry.installer), id);
  }
});
