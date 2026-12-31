// SPDX-License-Identifier: GPL-3.0-only
// saving the record of the original SSH state outside the app, and adding it again
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { DISCLAIMER_CHECKS } = require('#main/consent');
const { createRecords } = require('../node/records');
const { page, start } = require('./preview-page');

const RECORD = { schema: 'nbt-ssh-state-v1', debug_initial: 0, ssh_tcp_initial: 'refused', phase: 'opened',
  identity: ['HU_NBT2'], vin: 'WBAXX1234567890AB', hu_ip: '169.254.199.99', created_utc: '2026-12-28T10:00:00.123Z' };
const NAME = '20261228T100000Z_0123456789abcdef0123456789abcdef.json';
const text = changes => JSON.stringify({ ...RECORD, ...changes });

async function phone(t, { saved } = {}) {
  const folder = join(await fs.mkdtemp(join(tmpdir(), 'records-')), 'ssh-state');
  t.after(() => fs.rm(join(folder, '..'), { recursive: true, force: true }));
  if (saved) {
    await fs.mkdir(folder);
    await fs.writeFile(join(folder, NAME), saved);
  }
  const shared = [];
  const all = async () => Promise.all((await fs.readdir(folder).catch(() => []))
    .map(async name => JSON.parse(await fs.readFile(join(folder, name), 'utf8'))));
  return { all, folder, records: createRecords({ folder, share: async path => shared.push(path) }), shared };
}

test('a record that was saved comes back unchanged in an app without one', async t => {
  const { all, folder, records } = await phone(t);
  assert.deepEqual(await records.add(text()), { vinEnd: '67890AB' });
  assert.deepEqual(await all(), [RECORD]);
  assert.match((await fs.readdir(folder))[0], /^20261228T100000Z_[0-9a-f]{32}\.json$/);
});

test('an older copy never takes a record back, a newer one moves it on', async t => {
  const closed = await phone(t, { saved: text({ phase: 'closed' }) });
  await closed.records.add(text());
  assert.deepEqual(await closed.all(), [{ ...RECORD, phase: 'closed' }]);
  const opened = await phone(t, { saved: text() });
  await opened.records.add(text({ phase: 'closed' }));
  assert.deepEqual(await opened.all(), [{ ...RECORD, phase: 'closed' }]);
});

test('the record of another car is kept beside it', async t => {
  const { all, records } = await phone(t, { saved: text() });
  await records.add(text({ vin: 'WBAYY1234567890AB' }));
  assert.equal((await all()).length, 2);
});

test('a file that is not a record of this app is refused', async t => {
  const { all, records } = await phone(t);
  for (const bad of ['', 'no', '[]', text({ debug_initial: 1 }), text({ vin: 'short' }), text({ created_utc: 'today' }),
    text({ extra: 'x'.repeat(100000) }), undefined]) {
    await assert.rejects(records.add(bad), /not an SSH record/);
  }
  assert.deepEqual(await all(), []);
});

test('the records go to the share sheet, and without one the app says so', async t => {
  const { folder, records, shared } = await phone(t, { saved: text() });
  await records.save();
  assert.deepEqual(shared, [folder]);
  await assert.rejects((await phone(t)).records.save(), /No SSH record/);
});

test('Close SSH finds a record that was added again', async t => {
  const { preview, base } = await start(t, { gatewayPort: 0, ssh: 'locked' });
  const app = await page(t, base);
  await app('consent', { checks: DISCLAIMER_CHECKS });
  await app('ssh-unlock', {});
  const folder = join(preview.user, 'ssh-state');
  const [name] = await fs.readdir(folder);
  const saved = await fs.readFile(join(folder, name), 'utf8');
  await fs.rm(folder, { recursive: true });
  assert.equal((await app('ssh-state', {})).hasSavedRecord, false);
  await app.phone('record-add', saved);
  assert.equal((await app('ssh-state', {})).hasSavedRecord, true);
  await app('ssh-restore', {});
  assert.equal(JSON.parse(await fs.readFile(join(folder, (await fs.readdir(folder))[0]), 'utf8')).phase, 'closed');
  await assert.rejects(app.phone('record-add', 'no'), /not an SSH record/);
  const logs = join(preview.user, 'logs/installer');
  for (const log of await fs.readdir(logs)) {
    assert.ok(!(await fs.readFile(join(logs, log), 'utf8')).includes(JSON.parse(saved).vin), log);
  }
});
