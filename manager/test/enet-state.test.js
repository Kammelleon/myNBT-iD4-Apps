// SPDX-License-Identifier: GPL-3.0-only
// the durable original-state record: written once before opening, bound to one vehicle, validated on load
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const os = require('node:os');
const { join } = require('node:path');
const { randomUUID } = require('node:crypto');
const { test, before, after } = require('node:test');
const { statePath, saveState, loadState, SCHEMA } = require('#nbt/enet/state');

let dir;
before(async () => { dir = join(os.tmpdir(), 'enet-state-' + randomUUID()); await fs.mkdir(dir, { recursive: true }); });
after(async () => { await fs.rm(dir, { recursive: true, force: true }); });

const record = (extra = {}) => ({
  schema: SCHEMA, created_utc: '2026-12-21T00:00:00.000Z', vin: 'WBAXX1234567890AB',
  identity: ['HWEL_00000001_10_11_12'], gateway: '169.254.7.118', hu_ip: '169.254.199.99',
  debug_initial: 0, ssh_tcp_initial: 'refused', phase: 'opening', ...extra,
});

test('a saved record round-trips through load', async () => {
  const path = join(dir, 'round-trip.json');
  await saveState(path, record(), { create: true });
  assert.deepEqual(await loadState(path), record());
});

test('create refuses to overwrite an existing original-state file', async () => {
  const path = join(dir, 'once.json');
  await saveState(path, record(), { create: true });
  await assert.rejects(saveState(path, record({ vin: 'WBADIFFERENT12345' }), { create: true }),
    /already exists/);
  assert.equal((await loadState(path)).vin, 'WBAXX1234567890AB');  // the first record is intact
});

test('a phase update replaces the record atomically', async () => {
  const path = join(dir, 'update.json');
  await saveState(path, record(), { create: true });
  await saveState(path, record({ phase: 'opened' }));
  assert.equal((await loadState(path)).phase, 'opened');
});

test('a phase update never moves the record backward', async () => {
  const path = join(dir, 'monotonic.json');
  await saveState(path, record(), { create: true });
  await saveState(path, record({ phase: 'closed', closed_utc: '2026-12-21T01:00:00.000Z' }));
  // a stale, overlapping write with an earlier phase must not resurrect the closed record
  await assert.rejects(saveState(path, record({ phase: 'opened' })), /newer SSH state \(closed\).*opened/);
  const after = await loadState(path);
  assert.equal(after.phase, 'closed');
  assert.equal(after.closed_utc, '2026-12-21T01:00:00.000Z');
  // re-writing the same phase in place is still allowed
  await saveState(path, record({ phase: 'closed', closed_utc: '2026-12-21T01:00:00.000Z' }));
  assert.equal((await loadState(path)).phase, 'closed');
});

test('overlapping updates to one record never lose the later phase', async () => {
  // the read-check-replace is serialized per path, so a closed and an opened update racing on the same file
  // always settle at closed, never back at opened; a plain whole-file replace would lose this under load
  for (let i = 0; i < 25; i++) {
    const path = join(dir, 'race-' + i + '.json');
    await saveState(path, record(), { create: true });
    await saveState(path, record({ phase: 'opened' }));
    await Promise.allSettled([
      saveState(path, record({ phase: 'closed', closed_utc: '2026-12-21T01:00:00.000Z' })),
      saveState(path, record({ phase: 'opened' })),
    ]);
    const after = await loadState(path);
    assert.equal(after.phase, 'closed', 'iteration ' + i);
    assert.equal(after.closed_utc, '2026-12-21T01:00:00.000Z', 'iteration ' + i);
  }
});

test('an advanceOnly write to an already-reached phase leaves the file untouched', async () => {
  const path = join(dir, 'advance-only.json');
  await saveState(path, record({ phase: 'closed', closed_utc: '2026-12-21T01:00:00.000Z' }), { create: true });
  // recording "closed" again keeps the first close time and does not rewrite the file (which may be read-only)
  await fs.chmod(path, 0o400);
  await saveState(path, record({ phase: 'closed', closed_utc: '2026-12-22T09:00:00.000Z' }), { advanceOnly: true });
  await fs.chmod(path, 0o600);
  assert.equal((await loadState(path)).closed_utc, '2026-12-21T01:00:00.000Z');
  // advanceOnly still writes a genuine forward step
  const forward = join(dir, 'advance-forward.json');
  await saveState(forward, record({ phase: 'closing' }), { create: true });
  await saveState(forward, record({ phase: 'closed', closed_utc: '2026-12-22T09:00:00.000Z' }), { advanceOnly: true });
  assert.equal((await loadState(forward)).phase, 'closed');
});

test('a phase update fails closed when the existing record cannot be read', async t => {
  const path = join(dir, 'read-error.json');
  await saveState(path, record({ phase: 'closed', closed_utc: '2026-12-21T01:00:00.000Z' }), { create: true });
  // a transient read error must not be read as "no record yet" and let a later phase regress silently
  t.mock.method(fs, 'readFile', async () => { const e = new Error('simulated EIO'); e.code = 'EIO'; throw e; });
  await assert.rejects(saveState(path, record({ phase: 'opened' })), /Could not read the existing SSH state record/);
});

test('load rejects a record that does not prove a clean starting point', async () => {
  for (const [name, bad] of [
    ['wrong-schema', record({ schema: 'other' })],
    ['debug-on', record({ debug_initial: 1 })],
    ['tcp-not-refused', record({ ssh_tcp_initial: 'open' })],
    ['bad-phase', record({ phase: 'running' })],
    ['no-identity', record({ identity: [] })],
    ['empty-identity-item', record({ identity: ['HWEL_00000001_10_11_12', ''] })],
    ['bad-vin', record({ vin: 'not-a-vin' })],
    ['empty-hu-ip', record({ hu_ip: '' })],
    ['non-ip-hu-ip', record({ hu_ip: 'not-an-ip' })],
  ]) {
    const path = join(dir, name + '.json');
    await fs.writeFile(path, JSON.stringify(bad));
    await assert.rejects(loadState(path), /restore is blocked/, name);
  }
});

test('statePath names files that sort by time', () => {
  const earlier = statePath(dir, () => new Date('2026-12-21T10:00:00Z'));
  const later = statePath(dir, () => new Date('2026-12-21T11:00:00Z'));
  assert.ok(earlier < later);
  assert.match(earlier, /20261221T100000Z_[0-9a-f]{32}\.json$/);
});
