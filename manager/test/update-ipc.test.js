// SPDX-License-Identifier: GPL-3.0-only
// the Manager never restarts for an update while it works on the head unit
const assert = require('node:assert/strict');
const { resolve } = require('node:path');
const { test } = require('node:test');

const handlers = new Map();
const opened = [];
require.cache[require.resolve('electron')] = { loaded: true, exports: {
  ipcMain: { handle: (channel, run) => handlers.set(channel, run) },
  shell: { openExternal: async url => opened.push(url) } } };
const { registerHandlers } = require('#main/ipc');

const frame = {};
const event = { senderFrame: frame, sender: { mainFrame: frame, isDestroyed: () => false, send() {} } };
const call = (channel, args) => handlers.get('installer:' + channel)(event, args);

function setup(updates, more = {}) {
  let quits = 0;
  const state = registerHandlers({ root: resolve(__dirname, '../..'), payload: '', userData: '', apps: new Map(),
    downloads: {}, updates, quit: () => { quits += 1; }, ...more });
  return { state, quits: () => quits };
}

test('a restart waits for the head unit, and the head unit waits for a restart', async () => {
  const search = Promise.withResolvers();
  const start = Promise.withResolvers();
  let restarts = 0;
  const { state, quits } = setup({ restart: () => { restarts += 1; return start.promise; } },
    { findHeadUnit: () => search.promise });
  const searching = call('search');
  assert.equal(state.isBusy(), true);
  assert.match((await call('update-restart')).error, /Another operation is in progress/);
  assert.equal(restarts, 0);
  search.resolve(null);
  await searching;

  const restarting = call('update-restart');
  assert.match((await call('search')).error, /Another operation is in progress/);
  assert.equal(state.isBusy(), false);
  assert.equal(quits(), 0);
  start.resolve();
  await restarting;
  assert.deepEqual([restarts, quits()], [1, 1]);
});

test('a failed restart keeps this Manager open and usable', async () => {
  const { quits } = setup({ restart: async () => { throw new Error('The new version did not start.'); } },
    { findHeadUnit: async () => null });
  assert.match((await call('update-restart')).error, /did not start/);
  assert.equal(quits(), 0);
  assert.deepEqual(await call('search'), { value: null });
});

test('the check is quiet offline and without an updater, and the releases page can be opened', async () => {
  setup(null);
  assert.deepEqual(await call('update-check'), { value: null });
  setup({ finish: async () => false, check: async () => { throw new Error('offline'); } });
  assert.deepEqual(await call('update-check'), { value: { replaced: false, offer: null } });
  await call('open-link', 'https://github.com/Kammelleon/myNBT-iD4-Apps/releases');
  assert.match((await call('open-link', 'https://example.com')).error, /Unknown link/);
  assert.deepEqual(opened, ['https://github.com/Kammelleon/myNBT-iD4-Apps/releases']);
});
