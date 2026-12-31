// SPDX-License-Identifier: GPL-3.0-only
// the handlers on a system that supplies its own window, browser and downloads
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join, resolve } = require('node:path');
const { test } = require('node:test');

require.cache[require.resolve('electron')] = { loaded: true, exports: new Proxy({}, {
  get(_target, name) { throw new Error('Electron was used: ' + String(name)); },
}) };
const { registerHandlers } = require('#main/ipc');
const { RELEASES_PAGE } = require('#main/updater');

async function setup(t) {
  const folder = await fs.mkdtemp(join(tmpdir(), 'host-'));
  t.after(() => fs.rm(folder, { recursive: true, force: true }));
  const handlers = new Map();
  const opened = [];
  const host = {
    handle: (channel, listener) => handlers.set(channel, listener),
    fetch: async () => { throw new Error('no internet'); },
    openLink: async url => opened.push(url),
    openFolder: async path => opened.push(path),
    confirmForceClose: async () => false,
  };
  registerHandlers({ root: resolve(__dirname, '../..'), userData: folder, apps: new Map(), adapters: () => [], host });
  const sent = [];
  const peer = { trusted: true, window: {}, send: (name, data) => sent.push([name, data]), gone: () => false };
  const call = (name, args, from = peer) => handlers.get('installer:' + name)(args, from);
  return { call, folder, opened, peer, sent };
}

test('the handlers run without Electron', async t => {
  const { call } = await setup(t);
  assert.deepEqual(await call('adapters'), { value: [] });
});

test('a request that is not trusted is refused', async t => {
  const { call, peer } = await setup(t);
  const refused = await call('adapters', undefined, { ...peer, trusted: false });
  assert.deepEqual(refused, { error: 'Invalid installer request.' });
});

test('logs open through the host', async t => {
  const { call, folder, opened } = await setup(t);
  const logs = join(folder, 'logs');
  assert.deepEqual(await call('open-logs'), { value: { folder: logs } });
  assert.deepEqual(opened, [logs]);
});

test('a known link opens through the host and no other one does', async t => {
  const { call, opened } = await setup(t);
  await call('open-link', RELEASES_PAGE);
  assert.deepEqual(opened, [RELEASES_PAGE]);
  assert.deepEqual(await call('open-link', 'https://example.com'), { error: 'Unknown link.' });
  assert.equal(opened.length, 1);
});

test('nothing is sent to a window that is gone', async t => {
  const { call, peer, sent } = await setup(t);
  await call('open-link', 'https://example.com', { ...peer, gone: () => true });
  assert.deepEqual(sent, []);
});
