// SPDX-License-Identifier: GPL-3.0-only
// verify the boundary between a short login check and managing installed apps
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

const options = { host: '169.254.199.99', port: 22, user: 'root', password: 'test-password' };
const key = { type: 'ssh-rsa', fingerprint: fingerprintOf('test-server') };
const ok = stdout => ({ code: 0, stdout: Buffer.from(stdout), stderr: Buffer.alloc(0) });

async function setup(t) {
  const folder = await fs.mkdtemp(join(tmpdir(), 'access-check-'));
  t.after(() => fs.rm(folder, { recursive: true, force: true }));
  const lines = [];
  const calls = [];
  const state = {
    folder, lines, calls, key, adapters: [], approved: true,
    system: ok('QNX\nx86pc\n6.5.0\n'), hmi: ok(''),
  };
  const frame = {};
  const sender = { mainFrame: frame, send() {}, isDestroyed: () => false };
  state.call = (name, args = options, senderFrame = frame) =>
    handlers.get('installer:' + name)({ senderFrame, sender }, args);
  registerHandlers({
    userData: folder, apps: new Map([['one', { id: 'one', remote: session => session }]]), downloads: {},
    adapters: () => state.adapters,
    journal: { write: line => lines.push(line), failure: reason => lines.push(reason), watch: session => session },
    hostPrompt: (_sender, { action }) => { calls.push(action); return state.approved; },
    manage: () => ({ status: () => { calls.push('status'); return { installed: true }; } }),
    connectHeadUnit: async ({ verifyHostKey, localAddress }, _log, onClose) => {
      calls.push(localAddress ?? 'auto');
      await verifyHostKey(state.key, new AbortController().signal);
      calls.push('login');
      if (state.failed) throw new Error('Login failed.');
      return {
        async execute(command, how) {
          calls.push(command);
          assert.equal(how.stdin.length, 0);
          assert.equal(how.strictLimit, true);
          if (command === SYSTEM) return state.system;
          if (command === HMI_DIRECTORY) return state.hmi;
          assert.fail('Unexpected command');
        },
        close() { calls.push('closed'); onClose(); },
      };
    },
  });
  return state;
}

test('checking closes the session and never runs normal status or exposes a transport', async t => {
  const { call, lines, calls } = await setup(t);
  const check = await call('check-access', { ...options, unknown: { password: 'nested-secret' } });
  assert.deepEqual(check, { value: { system: 'QNX 6.5.0 x86pc', hmi: true } });
  assert.deepEqual(calls, ['auto', 'confirm', 'login', SYSTEM, HMI_DIRECTORY, 'closed']);
  assert.match((await call('operate', { id: 'one', operation: 'status' })).error, /Connect to/);
  assert.doesNotMatch(lines.join(' '), /test-password|nested-secret|SHA256:/);
  calls.length = 0;
  assert.deepEqual((await call('connect')).value, { one: { installed: true } });
  assert.deepEqual(calls, ['auto', 'login', SYSTEM, HMI_DIRECTORY, 'status']);
  for (const action of ['check-access', 'ssh-state']) {
    assert.match((await call(action)).error, /Disconnect/);
  }
  await call('disconnect', {});
  assert.equal(calls.at(-1), 'closed');
});

test('wrong login, unsupported QNX and failed HMI checks never pin or resume removal', async t => {
  const state = await setup(t);
  state.failed = true;
  assert.match((await state.call('connect')).error, /Login failed/);
  state.failed = false;
  const valid = state.system;
  for (const response of [ok('Linux x86 6.5'), ok('QNX arm 6.5'), ok('QNX x86 7.0'),
    ok('QNX x86 6.5 extra'), { ...valid, code: 2 }, { ...valid, stderr: Buffer.from('error') }]) {
    state.system = response;
    assert.match((await state.call('connect')).error, /system could not be verified/);
    assert.equal(state.calls.at(-1), 'closed');
  }
  state.system = valid;
  state.hmi = ok('unexpected data');
  assert.match((await state.call('check-access')).error, /HMI data directory/);
  assert.equal(state.calls.at(-1), 'closed');
  assert.ok(!state.calls.includes('status'));
  assert.deepEqual(await fs.readdir(state.folder), []);
});

test('a different key on the same endpoint cannot reach authentication or the application checks', async t => {
  const state = await setup(t);
  await state.call('check-access');
  state.calls.length = 0;
  state.key = { ...key, fingerprint: fingerprintOf('replacement') };
  for (const action of ['check-access', 'connect']) {
    assert.match((await state.call(action)).error, /SSH host key changed/);
  }
  assert.deepEqual(state.calls, ['auto', 'auto']);
});

test('forgetting a changed key lets the next login ask about the new one', async t => {
  const state = await setup(t);
  await state.call('check-access');
  state.key = { ...key, fingerprint: fingerprintOf('replacement') };
  assert.match((await state.call('connect')).error, /^SSH host key changed/);

  state.approved = false;
  assert.deepEqual((await state.call('forget-host-key')).value, { forgotten: false });
  assert.match((await state.call('connect')).error, /^SSH host key changed/);

  state.approved = true;
  assert.deepEqual((await state.call('forget-host-key')).value, { forgotten: true });
  state.calls.length = 0;
  state.approved = false;
  assert.match((await state.call('connect')).error, /not confirmed/);   // forgetting alone trusts nothing
  assert.deepEqual(state.calls, ['auto', 'confirm']);
  state.approved = true;
  assert.deepEqual((await state.call('connect')).value, { one: { installed: true } });
  await state.call('disconnect');
  state.calls.length = 0;
  await state.call('connect');
  assert.deepEqual(state.calls.slice(0, 2), ['auto', 'login']);   // the new key is the saved one now
  assert.match((await state.call('forget-host-key')).error, /Disconnect/);
  assert.doesNotMatch(state.lines.join(' '), /test-password/);
  await state.call('disconnect');
});

test('unrelated frames, ambiguous adapters and simultaneous operations are rejected', async t => {
  const state = await setup(t);
  state.adapters = ['169.254.1.1', '169.254.2.1'].map(address => ({ address, linkLocal: true }));
  assert.match((await state.call('check-access', options, {})).error, /Invalid installer request/);
  assert.match((await state.call('connect')).error, /Choose the network adapter/);
  assert.match((await state.call('check-access', { ...options, localAddress: 'gone' })).error, /no longer/);
  assert.deepEqual(state.calls, []);
  const answer = Promise.withResolvers();
  state.approved = answer.promise;
  const check = state.call('check-access', { ...options, localAddress: '169.254.2.1' });
  assert.match((await state.call('connect')).error, /in progress/);
  for (const action of ['ssh-state', 'forget-host-key']) {
    assert.match((await state.call(action)).error, /in progress/);
  }
  answer.resolve(false);
  assert.match((await check).error, /not confirmed/);
  assert.deepEqual(state.calls, ['169.254.2.1', 'confirm']);
});
