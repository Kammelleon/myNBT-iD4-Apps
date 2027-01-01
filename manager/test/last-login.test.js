// SPDX-License-Identifier: GPL-3.0-only
// what the window keeps of a login made by hand
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { keep, read } = require('../src/renderer/last-login.js');

function storage(text) {
  const items = new Map(text === undefined ? [] : [['last-login', text]]);
  return { items, getItem: key => items.get(key) ?? null, setItem: (key, value) => items.set(key, value) };
}

test('the address, port and user come back, the password is not kept', () => {
  const kept = storage();
  keep(kept, { host: '192.168.16.149', port: 8000, user: 'admin', password: 'secret', localAddress: '' });
  assert.deepEqual(read(kept), { host: '192.168.16.149', port: 8000, user: 'admin' });
  assert.ok([...kept.items.values()].every(text => !text.includes('secret')));
});

test('nothing kept, or something damaged, leaves the defaults', () => {
  const login = { host: 'a', port: 22, user: 'root' };
  const odd = [{ ...login, host: '' }, { ...login, port: 0 }, { ...login, port: '22' }, { ...login, user: 5 }, null, []];
  for (const text of [undefined, 'not json', ...odd.map(value => JSON.stringify(value))]) {
    assert.equal(read(storage(text)), undefined, text);
  }
});

test('a storage that fails does not stop a login', () => {
  const broken = { getItem() { throw new Error('no'); }, setItem() { throw new Error('no'); } };
  assert.doesNotThrow(() => keep(broken, { host: 'a', port: 22, user: 'root' }));
  assert.equal(read(broken), undefined);
});
