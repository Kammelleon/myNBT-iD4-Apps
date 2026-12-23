// SPDX-License-Identifier: GPL-3.0-only
// the Manager entry point for SSH over ENET: a read-only state check, open, and close, all while disconnected
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { fingerprintOf } = require('#nbt/ssh');
const { SYSTEM, HMI_DIRECTORY } = require('#nbt/access');

const handlers = new Map();
const ipcMain = { handle: (name, fn) => handlers.set(name, fn) };
require.cache[require.resolve('electron')] = { loaded: true, exports: { ipcMain } };
const { registerHandlers } = require('#main/ipc');

const ok = stdout => ({ code: 0, stdout: Buffer.from(stdout), stderr: Buffer.alloc(0) });
const login = { host: '169.254.199.99', port: 22, user: 'root', password: 'test-password' };
// a valid original-state record, and a record file name as the engine writes it (timestamp + 32 hex)
const record = (vin, extra = {}) => JSON.stringify({ schema: 'nbt-ssh-state-v1', phase: 'opened',
  debug_initial: 0, ssh_tcp_initial: 'refused', identity: ['HWEL'], vin, hu_ip: '169.254.199.99',
  created_utc: '2026-12-21T08:00:00.500Z', ...extra });
const name = (stamp, hex) => `${stamp}_${hex.repeat(32)}.json`;

async function setup(t, overrides = {}) {
  const folder = await fs.mkdtemp(join(tmpdir(), 'ssh-access-'));
  t.after(() => fs.rm(folder, { recursive: true, force: true }));
  const calls = [];
  const state = { folder, calls, adapters: [] };
  const frame = {};
  const sender = { mainFrame: frame, send() {}, isDestroyed: () => false };
  state.call = (name, args = {}, senderFrame = frame) =>
    handlers.get('installer:' + name)({ senderFrame, sender }, args);
  registerHandlers({
    userData: folder, apps: new Map(), downloads: {},
    adapters: () => state.adapters,
    journal: { write() {}, failure() {}, watch: session => session },
    hostPrompt: () => true,   // approve the host key so a connect in a test does not open the real dialog
    probeSshState: async options => {
      calls.push(['state', options.localAddress]);
      return { huIp: '169.254.199.99', vin: 'WBAXX1234567890AB', debug: 1, port: 'refused', identity: ['HWEL'] };
    },
    openSsh: async options => {
      calls.push(['unlock', options.localAddress, options.stateDir]);
      return { huIp: '169.254.199.99', vin: 'WBAXX1234567890AB', banner: 'SSH-2.0-dropbear',
        statePath: join(options.stateDir, 'record.json') };
    },
    closeSsh: async options => {
      calls.push(['restore', options.localAddress, options.statePath]);
      return { huIp: '169.254.199.99', vin: 'WBAXX1234567890AB', port: 'refused' };
    },
    connectHeadUnit: async ({ verifyHostKey }, _log, onClose) => {
      await verifyHostKey({ type: 'ssh-rsa', fingerprint: fingerprintOf('server') }, new AbortController().signal);
      return {
        async execute(command) {
          if (command === SYSTEM) return ok('QNX\nx86pc\n6.5.0\n');
          if (command === HMI_DIRECTORY) return ok('');
          assert.fail('unexpected command');
        },
        close() { onClose(); },
      };
    },
    ...overrides,
  });
  return state;
}

test('ssh-state reports the unit read-only with a shortened VIN and passes the chosen adapter', async t => {
  const { call, calls } = await setup(t);
  const result = await call('ssh-state');
  assert.deepEqual(result.value, { huIp: '169.254.199.99', vin: '…' + 'WBAXX1234567890AB'.slice(-7), debug: 1,
    port: 'refused', identity: ['HWEL'], hasSavedRecord: false, forceClose: null });   // the full VIN stays in the main process
  assert.deepEqual(calls, [['state', undefined]]);   // no adapter chosen means automatic
});

test('ssh-state offers Close when a saved original state still waits for this unit', async t => {
  const { call, folder } = await setup(t);   // the probe answers VIN WBAXX1234567890AB, identity HWEL, 169.254.199.99
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')), record('WBAXX1234567890AB'));   // opened, matches the unit
  assert.equal((await call('ssh-state')).value.hasSavedRecord, true);
});

test('ssh-state does not offer Close once the saved state is closed', async t => {
  const { call, folder } = await setup(t);
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')),
    record('WBAXX1234567890AB', { phase: 'closed' }));   // already restored: nothing left to close
  assert.equal((await call('ssh-state')).value.hasSavedRecord, false);
});

test('a single unclosed record for another unit does not offer Close', async t => {
  const { call, folder } = await setup(t);   // the probe answers VIN WBAXX1234567890AB
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')), record('WBAZZ0000000000ZZ'));   // another unit, unclosed
  assert.equal((await call('ssh-state')).value.hasSavedRecord, false);   // no match, so the single-file count is no shortcut
});

test('a single malformed record does not offer Close', async t => {
  const { call, folder } = await setup(t);
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')), 'not json');   // unreadable: counts as no record
  assert.equal((await call('ssh-state')).value.hasSavedRecord, false);
});

test('a record store that cannot be listed does not fail the read-only probe', async t => {
  const { call, folder } = await setup(t);
  // a file where the state folder is expected makes the directory read fail with a non-ENOENT error
  await fs.writeFile(join(folder, 'ssh-state'), 'not a directory');
  const result = await call('ssh-state');
  assert.equal(result.error, undefined);              // the probe still returns the unit state
  assert.equal(result.value.hasSavedRecord, false);   // a record-read failure leaves Close unoffered
});

test('ssh-state and restore agree: the newest matching record, closed, offers no Close', async t => {
  // Check must judge the same record Close would pick (the newest by created_utc), not just any unclosed one
  const { call, folder } = await setup(t);
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')),
    record('WBAXX1234567890AB', { created_utc: '2026-12-21T08:00:00.100Z' }));                  // older, still opened
  await fs.writeFile(join(dir, name('20261222T080000Z', 'b')),
    record('WBAXX1234567890AB', { phase: 'closed', created_utc: '2026-12-21T09:00:00.000Z' }));  // newest, closed
  assert.equal((await call('ssh-state')).value.hasSavedRecord, false);
});

test('a closed record with an unreadable creation time still offers no Close', async t => {
  // an unparseable time makes the order ambiguous, but a closed record has nothing to close whatever its timestamp
  const { call, folder } = await setup(t);
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')),
    record('WBAXX1234567890AB', { phase: 'closed', created_utc: 'not-a-time' }));
  assert.equal((await call('ssh-state')).value.hasSavedRecord, false);
});

test('an ambiguous set of matching records, all closed, offers no Close', async t => {
  const { call, folder } = await setup(t);
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')),
    record('WBAXX1234567890AB', { phase: 'closed', created_utc: 'not-a-time' }));  // unreadable time: order ambiguous
  await fs.writeFile(join(dir, name('20261222T080000Z', 'b')),
    record('WBAXX1234567890AB', { phase: 'closed' }));
  assert.equal((await call('ssh-state')).value.hasSavedRecord, false);   // nothing unclosed, so no Close despite the ambiguity
});

test('an ambiguous set with an unclosed record still offers Close so its diagnostic can surface', async t => {
  const { call, folder } = await setup(t);
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')),
    record('WBAXX1234567890AB', { created_utc: 'not-a-time' }));   // opened, unreadable time
  await fs.writeFile(join(dir, name('20261222T080000Z', 'b')),
    record('WBAXX1234567890AB', { phase: 'closed' }));
  assert.equal((await call('ssh-state')).value.hasSavedRecord, true);
});

test('a chosen adapter must still exist, and is passed through to the engine', async t => {
  const { call, calls, ...state } = await setup(t);
  state.adapters.push({ address: '169.254.7.9', linkLocal: true });
  await call('ssh-state', { localAddress: '169.254.7.9' });
  assert.deepEqual(calls.at(-1), ['state', '169.254.7.9']);
  assert.match((await call('ssh-unlock', { localAddress: '169.254.0.0' })).error, /no longer/);
});

test('unlock creates the state folder and opens SSH with it', async t => {
  const { call, calls, folder } = await setup(t);
  const result = await call('ssh-unlock');
  assert.equal(result.value.banner, 'SSH-2.0-dropbear');
  assert.deepEqual(calls, [['unlock', undefined, join(folder, 'ssh-state')]]);
  assert.ok((await fs.stat(join(folder, 'ssh-state'))).isDirectory(), 'the state folder is created');
});

test('restore reports no state when none has been saved', async t => {
  const { call } = await setup(t);
  assert.match((await call('ssh-restore')).error, /No saved SSH state/);
});

test('restore closes the one saved record, ignoring folders and stray json', async t => {
  const { call, calls, folder } = await setup(t);
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, 'notes.json'), '{}');                        // not a record file name
  await fs.mkdir(join(dir, name('20261224T100000Z', 'f')));                 // a folder shaped like a record
  assert.match((await call('ssh-restore')).error, /No saved SSH state/);    // nothing usable yet
  const only = name('20261221T090000Z', 'b');
  await fs.writeFile(join(dir, only), record('WBAXX1234567890AB'));
  calls.length = 0;
  await call('ssh-restore');
  assert.deepEqual(calls, [['restore', undefined, join(dir, only)]]);       // no VIN probe for a single record
});

test('with several units saved, restore closes the one whose VIN is connected', async t => {
  const { call, calls, folder } = await setup(t);   // probeSshState answers with VIN WBAXX1234567890AB
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  const mine = name('20261222T080000Z', 'd');
  await fs.writeFile(join(dir, name('20261223T080000Z', 'e')), record('WBAZZ0000000000ZZ'));   // newer, other unit
  await fs.writeFile(join(dir, mine), record('WBAXX1234567890AB'));                             // older, this unit
  calls.length = 0;
  await call('ssh-restore');
  assert.deepEqual(calls.at(-1), ['restore', undefined, join(dir, mine)]);   // matched by VIN, not by newest file
});

test('restore skips a same-VIN record whose identity no longer matches the unit', async t => {
  const { call, calls, folder } = await setup(t);   // probe: VIN WBAXX1234567890AB, identity ['HWEL'], huIp 169.254.199.99
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  const matching = name('20261221T080000Z', 'a');
  await fs.writeFile(join(dir, matching), record('WBAXX1234567890AB'));                     // older, matches all bindings
  await fs.writeFile(join(dir, name('20261222T080000Z', 'b')),                              // newer, same VIN, other identity
    record('WBAXX1234567890AB', { identity: ['SWAPPED'] }));
  calls.length = 0;
  await call('ssh-restore');
  assert.deepEqual(calls.at(-1), ['restore', undefined, join(dir, matching)]);
});

test('among same-second records, restore closes the one created last, not the last file name', async t => {
  const { call, calls, folder } = await setup(t);
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  const earlierName = name('20261221T080000Z', '0');   // same whole second; file name sorts first
  const laterName = name('20261221T080000Z', 'f');      // same whole second; file name sorts last
  await fs.writeFile(join(dir, laterName), record('WBAXX1234567890AB', { phase: 'closed',
    created_utc: '2026-12-21T08:00:00.100Z' }));                               // older by the clock, name sorts last
  await fs.writeFile(join(dir, earlierName), record('WBAXX1234567890AB', { created_utc: '2026-12-21T08:00:00.900Z' }));
  calls.length = 0;
  await call('ssh-restore');
  assert.deepEqual(calls.at(-1), ['restore', undefined, join(dir, earlierName)]);   // newest by created_utc
});

// Date.parse accepts a date-only string, a Z-less time (as local), a bare number, an impossible calendar date
// (rolled into the next month) and a truncated fraction; none is a stamp the engine writes with toISOString,
// so each must stop selection rather than silently rank a tampered record
for (const bad of ['not-a-date', '2026-12-21T08:15:00.900', '2026-12-21', 0, '2026-02-29T08:00:00.000Z',
  '2026-04-31T08:00:00.000Z', '2026-12-21T08:00:00.09Z', '2026-12-21T08:00:00.0Z',
  '2026-12-21T08:00:00.000+01:00']) {
  test(`restore refuses to guess when a matching record's creation time is ${JSON.stringify(bad)}`, async t => {
    const { call, calls, folder } = await setup(t);
    const dir = join(folder, 'ssh-state');
    await fs.mkdir(dir, { recursive: true });
    await fs.writeFile(join(dir, name('20261221T080000Z', 'a')), record('WBAXX1234567890AB', { created_utc: bad }));
    await fs.writeFile(join(dir, name('20261222T080000Z', 'b')), record('WBAXX1234567890AB'));
    assert.match((await call('ssh-restore')).error, /cannot tell which is newest/);
    assert.ok(!calls.some(([kind]) => kind === 'restore'), 'close is never called on an ambiguous timestamp');
  });
}

test('restore accepts a whole-second UTC creation time and orders it correctly', async t => {
  const { call, calls, folder } = await setup(t);
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  const older = name('20261221T080000Z', 'a');
  const newer = name('20261222T080000Z', 'b');
  await fs.writeFile(join(dir, older), record('WBAXX1234567890AB', { created_utc: '2026-12-21T08:00:00.000Z' }));
  await fs.writeFile(join(dir, newer), record('WBAXX1234567890AB', { created_utc: '2026-12-21T09:00:00Z' }));
  assert.deepEqual((await call('ssh-restore')).value, { huIp: '169.254.199.99', vin: '…' + 'WBAXX1234567890AB'.slice(-7),
    port: 'refused' });
  assert.deepEqual(calls.at(-1), ['restore', undefined, join(dir, newer)]);   // whole second parsed and ranked last
});

test('restore reports no match without leaking the VIN, and skips a corrupt record', async t => {
  const { call, folder } = await setup(t);
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')), record('WBAZZ0000000000ZZ'));   // another unit
  await fs.writeFile(join(dir, name('20261222T080000Z', 'b')), 'not json');                     // corrupt: skipped, not an error
  const result = await call('ssh-restore');
  assert.match(result.error, /No saved SSH state for the connected head unit/);
  assert.ok(!result.error.includes('WBAXX1234567890AB'), 'the no-match error does not contain the VIN');
});

test('a failed close keeps its warning but redacts the VIN from the error', async t => {
  const { call, folder } = await setup(t, {
    closeSsh: async () => { throw new Error('SSH may still be open on 169.254.199.99 (VIN WBAXX1234567890AB).'); },
  });
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')), record('WBAXX1234567890AB'));   // single record, fast path
  const result = await call('ssh-restore');
  assert.match(result.error, /SSH may still be open/);                                          // the warning survives
  assert.ok(!result.error.includes('WBAXX1234567890AB'), 'the VIN is redacted from the error');
});

// a probe for a unit opened by another tool: open on port 22, no saved record on this PC
const openUnit = (extra = {}) => async () => ({ huIp: '169.254.199.99', vin: 'WBAXX1234567890AB', debug: 1,
  port: 'open', identity: ['HWEL'], gateway: '169.254.199.99', link: '169.254.7.9', ...extra });

test('ssh-state offers a forced close for an open unit with no saved record, hiding the gateway and link', async t => {
  const { call } = await setup(t, { probeSshState: openUnit() });
  const result = await call('ssh-state');
  assert.equal(result.value.hasSavedRecord, false);
  assert.match(result.value.forceClose, /^[0-9a-f-]{36}$/);   // a single-use token, not the gateway or link
  assert.equal(result.value.gateway, undefined);              // the gateway and link stay in the main process
  assert.equal(result.value.link, undefined);
  assert.equal(result.value.vin, '…' + 'WBAXX1234567890AB'.slice(-7));   // the full VIN never reaches the window
});

test('ssh-state offers no forced close when a saved record exists for the unit', async t => {
  const { call, folder } = await setup(t, { probeSshState: openUnit() });
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')), record('WBAXX1234567890AB'));
  const result = await call('ssh-state');
  assert.equal(result.value.hasSavedRecord, true);   // a record for this unit means the restore path, not force-close
  assert.equal(result.value.forceClose, null);
});

test('ssh-state offers no forced close when the unit is not open on port 22', async t => {
  const { call } = await setup(t);   // the default probe reports debug on but port 22 refused
  assert.equal((await call('ssh-state')).value.forceClose, null);
});

test('force-close consumes the check token and hands the full unit to the engine', async t => {
  const forceCalls = [];
  const { call } = await setup(t, {
    probeSshState: openUnit(), confirmForceClose: async () => true,
    forceClose: async options => { forceCalls.push(options.expected); return { huIp: '169.254.199.99',
      vin: 'WBAXX1234567890AB', port: 'refused' }; },
  });
  const id = (await call('ssh-state')).value.forceClose;
  const result = await call('ssh-force-close', { id });
  assert.deepEqual(result.value, { huIp: '169.254.199.99', vin: '…' + 'WBAXX1234567890AB'.slice(-7), port: 'refused' });
  assert.equal(forceCalls.length, 1);
  assert.equal(forceCalls[0].vin, 'WBAXX1234567890AB');        // full VIN, gateway and link reach the engine, not the window
  assert.equal(forceCalls[0].gateway, '169.254.199.99');
  assert.equal(forceCalls[0].link, '169.254.7.9');
});

test('force-close refuses a token a later check has replaced', async t => {
  const { call } = await setup(t, { probeSshState: openUnit(), confirmForceClose: async () => true,
    forceClose: async () => ({ port: 'refused' }) });
  const first = (await call('ssh-state')).value.forceClose;
  await call('ssh-state');   // a second check mints a new token and retires the first
  assert.match((await call('ssh-force-close', { id: first })).error, /expired/);
});

test('force-close refuses a token that does not match the pending check', async t => {
  const { call } = await setup(t, { probeSshState: openUnit(), confirmForceClose: async () => true,
    forceClose: async () => assert.fail('the engine must not run for a wrong token') });
  await call('ssh-state');
  assert.match((await call('ssh-force-close', { id: 'not-the-token' })).error, /expired/);
});

test('force-close that is cancelled at the prompt changes nothing', async t => {
  const forceCalls = [];
  const { call } = await setup(t, {
    probeSshState: openUnit(), confirmForceClose: async () => false,
    forceClose: async options => { forceCalls.push(options); return { port: 'refused' }; },
  });
  const id = (await call('ssh-state')).value.forceClose;
  assert.deepEqual((await call('ssh-force-close', { id })).value, { cancelled: true });
  assert.equal(forceCalls.length, 0, 'the engine is never called when consent is refused');
});

test('a cancelled force-close keeps the token so the owner can retry without re-checking', async t => {
  let allow = false;
  const forceCalls = [];
  const { call } = await setup(t, {
    probeSshState: openUnit(), confirmForceClose: async () => allow,
    forceClose: async () => { forceCalls.push(1); return { huIp: '169.254.199.99',
      vin: 'WBAXX1234567890AB', port: 'refused' }; },
  });
  const id = (await call('ssh-state')).value.forceClose;
  assert.deepEqual((await call('ssh-force-close', { id })).value, { cancelled: true });   // cancelled at the prompt
  allow = true;
  assert.equal((await call('ssh-force-close', { id })).value.port, 'refused');            // the same token still works
  assert.equal(forceCalls.length, 1);
});

test('force-close stops if a saved record for the unit appears after the check', async t => {
  const { call, folder } = await setup(t, {
    probeSshState: openUnit(), confirmForceClose: async () => true,
    forceClose: async () => assert.fail('the engine must not run once a record exists'),
  });
  const id = (await call('ssh-state')).value.forceClose;   // offered: no record yet
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(join(dir, name('20261221T080000Z', 'a')), record('WBAXX1234567890AB'));
  assert.match((await call('ssh-force-close', { id })).error, /Could not confirm this unit has no saved state/);
});

test('force-close is refused while a session is connected', async t => {
  const { call } = await setup(t);
  await call('connect', login);
  assert.match((await call('ssh-force-close', { id: 'anything' })).error, /Disconnect/);
  await call('disconnect');
});

test('the saved SSH key channel is gone, while check-access and the SSH-over-ENET channels remain', async t => {
  await setup(t);
  assert.equal(handlers.has('installer:saved-host-key'), false);
  for (const channel of ['installer:check-access', 'installer:ssh-state', 'installer:ssh-unlock',
    'installer:ssh-restore', 'installer:ssh-force-close']) {
    assert.ok(handlers.has(channel), channel + ' is registered');
  }
});

test('the SSH operations are refused while an SSH session is connected', async t => {
  const { call, calls } = await setup(t);
  assert.deepEqual((await call('connect', login)).value, {});
  for (const operation of ['ssh-state', 'ssh-unlock', 'ssh-restore']) {
    assert.match((await call(operation)).error, /Disconnect/);
  }
  assert.ok(!calls.some(([kind]) => ['state', 'unlock', 'restore'].includes(kind)), 'the engine is never called');
  await call('disconnect');
});

test('after the session has ended, Close restores the saved record', async t => {
  const { call, calls, folder } = await setup(t);
  const dir = join(folder, 'ssh-state');
  await fs.mkdir(dir, { recursive: true });
  const file = name('20261221T080000Z', 'a');
  await fs.writeFile(join(dir, file), record('WBAXX1234567890AB'));
  await call('connect', login);
  await call('disconnect');
  assert.equal((await call('ssh-restore')).error, undefined);
  assert.deepEqual(calls.at(-1), ['restore', undefined, join(dir, file)]);
});

test('only one SSH operation runs at a time', async t => {
  const state = await setup(t);
  const pending = Promise.withResolvers();
  const slow = { openSsh: async () => { state.calls.push('slow'); return pending.promise; } };
  // re-register with a slow unlock to hold the busy lock
  registerHandlers({ userData: state.folder, apps: new Map(), downloads: {}, adapters: () => [],
    journal: { write() {}, failure() {}, watch: s => s }, ...slow,
    probeSshState: async () => ({}), closeSsh: async () => ({}) });
  const running = state.call('ssh-unlock');
  assert.match((await state.call('ssh-state')).error, /in progress/);
  pending.resolve({ banner: 'SSH-2.0-dropbear' });
  assert.deepEqual((await running).value, { banner: 'SSH-2.0-dropbear' }, 'the first operation ran and returned');
  assert.ok(state.calls.includes('slow'), 'the first operation reached the engine');
});
