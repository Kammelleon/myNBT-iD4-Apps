// SPDX-License-Identifier: GPL-3.0-only
// Check for updates compares the files on the head unit with the build and never writes
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { checkPageUpdate } = require('#nbt/page-update');
const { BoostAndTorqueNbt } = require('#boost/remote');
const { DIRECTORY, FILES } = require('#boost/paths');
const app = require('#boost/descriptor');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { fakePayload } = require('#tools/fake-payload');
const N55 = { ecu: '12', live: '4205', liveScale: '0.078125', ambient: '4201', ambientScale: '0.0390625' };

test('a page is current only when every payload file matches', async t => {
  const root = await fs.mkdtemp(join(__dirname, 'update-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const fake = new FakeHeadUnit(join(root, 'car'));
  const nbt = new BoostAndTorqueNbt(fake);
  await fake.seed();
  await fakePayload(join(root, 'payload'));
  const { providers, files } = await app.loadPayload(join(root, 'payload'), true);

  assert.deepEqual(await checkPageUpdate(nbt, files), { current: false });
  await app.install(nbt, providers, files, () => {}, undefined, { dids: N55 });
  fake.sent.length = 0;
  assert.deepEqual(await checkPageUpdate(nbt, files), { current: true });
  assert.ok(fake.sent.every(command => command.startsWith("cksum '")), fake.sent.join('\n'));

  await fs.writeFile(fake.path(DIRECTORY + '/' + FILES[0]), Buffer.from('older build'));
  assert.deepEqual(await checkPageUpdate(nbt, files), { current: false });
});

test('the checksum helper refuses files outside the payload', async () => {
  const nbt = new BoostAndTorqueNbt({ execute: () => assert.fail('no command expected') });
  await assert.rejects(nbt.payloadChecksum('../../etc/passwd'), /Not a payload file/);
});
