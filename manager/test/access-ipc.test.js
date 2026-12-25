// SPDX-License-Identifier: GPL-3.0-only
// verify the boundary between a short login check and managing installed apps
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { SYSTEM, HMI_DIRECTORY } = require('#nbt/access');

const handlers = new Map();
const ipcMain = { handle: (name, fn) => handlers.set(name, fn) };
require.cache[require.resolve('electron')] = { loaded: true, exports: { ipcMain } };
const { registerHandlers } = require('#main/ipc');

const options = { host: '169.254.199.99', port: 22, user: 'root', password: 'test-password' };
const ok = stdout => ({ code: 0, stdout: Buffer.from(stdout), stderr: Buffer.alloc(0) });

async function setup(t, connectHeadUnit) {
  const folder = await fs.mkdtemp(join(tmpdir(), 'access-check-'));
  t.after(() => fs.rm(folder, { recursive: true, force: true }));
  const lines = [];
  const calls = [];
  const state = {
    folder, lines, calls, adapters: [],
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
    manage: () => ({ status: () => { calls.push('status'); return { installed: true }; } }),
    builtInPassword: 'built-in-secret',
    connectHeadUnit: connectHeadUnit ?? (async ({ localAddress, password }, _log, onClose) => {
      state.password = password;
      calls.push(localAddress ?? 'auto');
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
    }),
  });
  return state;
}

test('the demo signs in through the same IPC as a real head unit', async t => {
  const { call } = await setup(t, require('#tools/demo/head-unit').connect);
  assert.deepEqual(await call('connect'), { value: { one: { installed: true } } });
  await call('disconnect', {});
});

test('checking closes the session and never runs normal status or exposes a transport', async t => {
  const { call, lines, calls } = await setup(t);
  const check = await call('check-access', { ...options, unknown: { password: 'nested-secret' } });
  assert.deepEqual(check, { value: { system: 'QNX 6.5.0 x86pc', hmi: true } });
  assert.deepEqual(calls, ['auto', 'login', SYSTEM, HMI_DIRECTORY, 'closed']);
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

test('the built-in password is used only when asked for, and neither logged nor returned', async t => {
  const state = await setup(t);
  const { password: _typed, ...auto } = options;
  assert.match((await state.call('connect', auto)).error, /Fill in/);
  assert.equal(state.password, undefined);
  const answer = await state.call('connect', { ...auto, builtInPassword: true });
  assert.deepEqual(answer, { value: { one: { installed: true } } });
  assert.equal(state.password, 'built-in-secret');
  await state.call('connect');
  assert.equal(state.password, 'test-password');
  assert.doesNotMatch(state.lines.join(' '), /built-in-secret|test-password/);
  await state.call('disconnect', {});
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

test('unrelated frames, ambiguous adapters and simultaneous operations are rejected', async t => {
  const state = await setup(t);
  state.adapters = ['169.254.1.1', '169.254.2.1'].map(address => ({ address, linkLocal: true }));
  assert.match((await state.call('check-access', options, {})).error, /Invalid installer request/);
  assert.match((await state.call('connect')).error, /Choose the network adapter/);
  assert.match((await state.call('check-access', { ...options, localAddress: 'gone' })).error, /no longer/);
  assert.deepEqual(state.calls, []);
  let release;
  state.system = new Promise(resolve => { release = resolve; });
  const check = state.call('check-access', { ...options, localAddress: '169.254.2.1' });
  assert.match((await state.call('connect')).error, /in progress/);
  assert.match((await state.call('ssh-state')).error, /in progress/);
  release(ok('QNX\nx86pc\n6.5.0\n'));
  assert.deepEqual((await check).value, { system: 'QNX 6.5.0 x86pc', hmi: true });
  assert.deepEqual(state.calls, ['169.254.2.1', 'login', SYSTEM, HMI_DIRECTORY, 'closed']);
});
