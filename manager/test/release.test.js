// SPDX-License-Identifier: GPL-3.0-only
// verify what a release of the Manager carries, with the production loaders
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { validate } = require('#tools/verify_payload');

test('each advertised page loader must pass full validation', async t => {
  const root = await fs.mkdtemp(join(__dirname, 'release-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const page = {
    async loadPayload(path, full) {
      assert.equal(path, join(root, 'page'));
      assert.equal(full, true);
      throw new Error('incomplete page');
    },
  };
  const check = () => validate(new Map([['page', page]]), root, 'commit');
  await assert.rejects(check(), /incomplete page/);
  const old = join(root, 'old-app');
  await fs.mkdir(old);
  await fs.writeFile(join(old, 'file'), 'x');
  await assert.rejects(check(), /Unexpected payload entry/);
  await fs.rm(old, { recursive: true });
  await fs.writeFile(join(root, 'page'), 'file');
  await assert.rejects(check(), /Unexpected payload entry/);
});

test('an app installed from its own project\'s releases needs no files in the build', async t => {
  const root = await fs.mkdtemp(join(__dirname, 'release-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const phone = { releases: { repository: 'maker/package', asset: '-python.zip' } };
  assert.deepEqual(await validate(new Map([['phone', phone]]), root, 'commit'), {});
  await fs.mkdir(join(root, 'phone'));
  await assert.rejects(validate(new Map([['phone', phone]]), root, 'commit'), /Unexpected payload entry/);
});
