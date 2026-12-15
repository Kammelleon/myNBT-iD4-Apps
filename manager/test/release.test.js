// SPDX-License-Identifier: GPL-3.0-only
// verify what a release of the Manager carries, with the production loaders
const assert = require('node:assert/strict');
const { join } = require('node:path');
const { test } = require('node:test');
const { validate } = require('#tools/verify_payload');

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

test('an app installed from its own project\'s releases needs no files in the build', async () => {
  const phone = { releases: { repository: 'maker/package', asset: '-python.zip' } };
  assert.deepEqual(await validate(new Map([['phone', phone]]), 'payload', 'commit'), {});
});
