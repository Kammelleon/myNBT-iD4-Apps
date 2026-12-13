// SPDX-License-Identifier: GPL-3.0-only
// verify release inputs with the production phone loader
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join, dirname } = require('node:path');
const { test } = require('node:test');
const { validate } = require('#tools/verify_payload');
const phone = require('#nbt/phone/descriptor');
const { payload } = require('./fixtures/phone-sequences.json');

test('packaging refuses missing, incomplete, unversioned and stale phone bundles', async t => {
  const root = await fs.mkdtemp(join(__dirname, 'release-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const apps = new Map([['android-auto-and-carplay', phone]]);
  const check = () => validate(apps, root, 'abcdef12'.repeat(5));
  await assert.rejects(check(), /Payload missing/);
  const folder = join(root, 'phone');
  const files = payload.manifest.files;
  for (const [index, entry] of files.entries()) {
    const path = join(folder, entry.source);
    await fs.mkdir(dirname(path), { recursive: true });
    await fs.writeFile(path, Buffer.from(payload.data[index], 'base64'));
  }
  async function load(version, entries = files) {
    const manifest = { ...payload.manifest, version, files: entries };
    await fs.writeFile(join(folder, 'manifest.json'), JSON.stringify(manifest));
    return check();
  }
  for (const name of ['nbt_carplay', 'nbt_decoder']) {
    await assert.rejects(load('v-abcdef12+CLEAN', files.filter(file => !file.target.endsWith(name))), /missing/);
  }
  for (const version of ['v', 'v-abcdef12+DIRTY', 'v-12345678+CLEAN']) {
    await assert.rejects(load(version), /current phone sources|commit on GitHub/);
  }
  const record = await load('v-abcdef12+CLEAN');
  assert.equal(record.phone.revision, 'abcdef12'.repeat(5));
  assert.notDeepEqual(await load('other-abcdef12+CLEAN'), record);
  await fs.writeFile(join(folder, files[0].source), 'damaged');
  await assert.rejects(check(), /Payload damaged/);
});

test('each advertised page loader must pass full validation', async () => {
  const page = {
    async loadPayload(path, full) {
      assert.equal(path, join('payload', 'page'));
      assert.equal(full, true);
      throw new Error('incomplete page');
    },
  };
  await assert.rejects(validate(new Map([['page', page]]), 'payload', 'commit'), /incomplete page/);
});
