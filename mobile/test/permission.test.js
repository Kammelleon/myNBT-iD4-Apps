// SPDX-License-Identifier: GPL-3.0-only
// what the page explains before iOS asks, when access is off and when there is no adapter
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join, resolve } = require('node:path');
const { test } = require('node:test');
const vm = require('node:vm');

const FILE = join(resolve(__dirname, '..'), 'www/permission.js');

// access: the answers of the phone, one for each time it is asked; the last one stays
function page({ access = ['on'], explained = false, patient = true, adapters = [], fails } = {}) {
  const context = vm.createContext({});
  vm.runInContext(readFileSync(FILE, 'utf8'), context);
  const seen = [];
  const api = {
    adapters: async () => adapters,
    sshState: async options => {
      seen.push('sshState');
      if (fails) throw new Error(fails);
      return options;
    },
    connect: async () => seen.push('connect'),
    operate: async () => seen.push('operate'),
  };
  const known = { explained };
  const screens = {
    explain: async () => { seen.push('explain'); },
    off: async ready => {
      seen.push('off');
      if (!patient) return false;
      while (!await ready());
      return true;
    },
    adapter: () => { seen.push('adapter'); },
  };
  const ask = async () => {
    seen.push('ask');
    return access.length > 1 ? access.shift() : access[0];
  };
  const wrapped = context.withPermission({ api, access: ask, screens,
    memory: { get: () => known.explained, set: () => { known.explained = true; } } });
  return { seen, api: wrapped };
}

test('the reason comes before the phone asks, and only once', async () => {
  const { api, seen } = page();
  assert.deepEqual(await api.sshState({ localAddress: 'x' }), { localAddress: 'x' });
  await api.connect({});
  assert.deepEqual(seen, ['explain', 'ask', 'sshState', 'ask', 'connect']);
});

test('while access is off the steps are shown, and the request goes on once it is on', async () => {
  const { api, seen } = page({ access: ['off', 'off', 'on'], explained: true });
  await api.sshState({});
  assert.deepEqual(seen, ['ask', 'off', 'ask', 'ask', 'sshState']);
});

test('without access nothing is sent and the message has no error code', async () => {
  const { api, seen } = page({ access: ['off'], explained: true, patient: false });
  await assert.rejects(api.sshState({}), error => /access to devices on your network/.test(error.message) &&
    !/EHOST/.test(error.message));
  assert.deepEqual(seen, ['ask', 'off']);
});

test('a change over the open connection asks for nothing', async () => {
  const { api, seen } = page();
  await api.operate({});
  assert.deepEqual(seen, ['operate']);
});

test('no answer without an ENET address explains the adapter, with one it does not', async () => {
  const fails = 'No ENET gateway (DIAGADR 10) answered. Cable connected and ignition on?';
  const without = page({ explained: true, fails, adapters: [{ linkLocal: false }] });
  await assert.rejects(without.api.sshState({}), /No ENET gateway/);
  assert.deepEqual(without.seen, ['ask', 'sshState', 'adapter']);
  const linked = page({ explained: true, fails, adapters: [{ linkLocal: true }] });
  await assert.rejects(linked.api.sshState({}), /No ENET gateway/);
  assert.deepEqual(linked.seen, ['ask', 'sshState']);
});
