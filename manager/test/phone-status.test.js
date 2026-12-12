// SPDX-License-Identifier: GPL-3.0-only
// check the phone app registry and read-only package status
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join, resolve } = require('node:path');
const { test } = require('node:test');
const { fileURLToPath } = require('node:url');
const { discoverApps } = require('#main/apps');
const { RT, PLUGIN, SLOT_FILE, SLOT_INFO } = require('#nbt/phone/paths');
const { refused, readsOnly } = require('#nbt/phone/command-safety');

const ROOT = resolve(__dirname, '../..');
const apps = discoverApps(ROOT);
const phone = apps.get('carplay');
const quiet = () => {};

test('CarPlay and Android Auto share the same package and have preview cards', async () => {
  const android = apps.get('android-auto');
  assert.equal(phone.name, 'CarPlay');
  assert.equal(android.name, 'Android Auto');
  assert.equal(phone.payloadFolder, 'phone');
  assert.equal(android.payloadFolder, phone.payloadFolder);
  assert.equal(android.packageNote, phone.packageNote);
  for (const method of ['remote', 'loadPayload', 'install', 'uninstall', 'status', 'saveLogs', 'fileCount']) {
    assert.equal(typeof phone[method], 'function');
    assert.equal(android[method], phone[method]);
  }
  assert.equal(phone.fileCount(join(ROOT, 'build', 'missing-phone-payload')), 0);
  for (const app of [phone, android]) {
    const png = await fs.readFile(fileURLToPath(app.image));
    assert.equal(png.toString('ascii', 12, 16), 'IHDR');
    assert.equal(png.readUInt32BE(16), 1280);
    assert.equal(png.readUInt32BE(20), 480);
  }
});

test('phone status reads the loader, selected version and running slot without writes', async () => {
  const bytes = [
    [0, ''], [0, 'running=a\nselected=b\n'], [0, 'b\n'], [0, 'sample-version\n'],
    [1, ''], [1, ''], [1, ''], [1, ''],
  ];
  const commands = [];
  const remote = phone.remote({
    async execute(command, { stdin, check }) {
      assert.equal(refused(command), null);
      assert.ok(readsOnly(command), command);
      assert.equal(stdin.length, 0);
      assert.equal(check, false);
      commands.push(command);
      const [code, data] = bytes.shift();
      return { code, stdout: Buffer.from(data), stderr: Buffer.alloc(0) };
    },
  });
  assert.deepEqual(await phone.status(remote, quiet),
    { installed: true, selected: 'b', running: 'a', version: 'sample-version', flags: { armed: true } });
  assert.deepEqual(await phone.status(remote, quiet),
    { installed: false, selected: 'a', running: null, version: null, flags: { armed: false } });
  assert.deepEqual(commands.slice(0, 4), [
    `test -d '${PLUGIN}' && test -f '${PLUGIN}/libNbtAndroidAuto.so' && ` +
      `test -f '${PLUGIN}/NbtAndroidAuto.manifest' && test -d '${RT}'`,
    `cat '${SLOT_INFO}'`, `cat '${SLOT_FILE}'`, `cat '${RT}/slot-b/version'`,
  ]);
});

test('phone remote refuses a command before reaching the transport', async () => {
  const remote = phone.remote({ execute() { assert.fail('transport was reached'); } });
  await assert.rejects(remote.run(`rm -rf '${RT}/slot-a/..'`), /Refused.*'\.\.' in/);
  assert.throws(() => remote.read(`touch '${RT}/file'`), /Expected a read-only command/);
});
