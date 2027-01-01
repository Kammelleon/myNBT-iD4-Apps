// SPDX-License-Identifier: GPL-3.0-only
// the original-state record on a system that refuses hard links, such as Android
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const os = require('node:os');
const { join } = require('node:path');
const { test, before, after } = require('node:test');
const { saveState, loadState, SCHEMA } = require('#nbt/enet/state');

let dir;
before(async () => { dir = await fs.mkdtemp(join(os.tmpdir(), 'enet-links-')); });
after(async () => { await fs.rm(dir, { recursive: true, force: true }); });

const record = (extra = {}) => ({
  schema: SCHEMA, created_utc: '2026-12-21T00:00:00.000Z', vin: 'WBAXX1234567890AB',
  identity: ['HWEL_00000001_10_11_12'], gateway: '169.254.7.118', hu_ip: '169.254.199.99',
  debug_initial: 0, ssh_tcp_initial: 'refused', phase: 'opening', ...extra,
});

const refusing = code => async () => { throw Object.assign(new Error('link refused'), { code }); };

test('a record is created where hard links are refused', async () => {
  const folder = join(dir, 'no-links');
  const path = join(folder, 'record.json');
  await saveState(path, record(), { create: true, link: refusing('EACCES') });
  assert.deepEqual(await loadState(path), record());
  assert.deepEqual(await fs.readdir(folder), ['record.json']);
});

test('without hard links it still refuses to overwrite', async () => {
  const path = join(dir, 'no-links-once.json');
  const options = { create: true, link: refusing('EPERM') };
  await saveState(path, record(), options);
  await assert.rejects(saveState(path, record({ vin: 'WBADIFFERENT12345' }), options), /already exists/);
  assert.equal((await loadState(path)).vin, 'WBAXX1234567890AB');
});

test('without hard links two at once create one record', async () => {
  const path = join(dir, 'no-links-race.json');
  const options = { create: true, link: refusing('ENOTSUP') };
  const results = await Promise.allSettled([saveState(path, record(), options), saveState(path, record(), options)]);
  assert.deepEqual(results.map(({ status }) => status).sort(), ['fulfilled', 'rejected']);
});

test('without hard links another writer that is creating the record wins', async () => {
  const path = join(dir, 'no-links-claimed.json');
  await fs.writeFile(path + '.new', '');
  await assert.rejects(saveState(path, record(), { create: true, link: refusing('EACCES') }), /already exists/);
  await assert.rejects(fs.stat(path), { code: 'ENOENT' });
  await fs.stat(path + '.new');
});

test('a link that fails for another reason is not hidden', async () => {
  const path = join(dir, 'full.json');
  await assert.rejects(saveState(path, record(), { create: true, link: refusing('ENOSPC') }), /Could not write/);
  await assert.rejects(fs.stat(path), { code: 'ENOENT' });
});
