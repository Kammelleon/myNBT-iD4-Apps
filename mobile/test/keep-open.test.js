// SPDX-License-Identifier: GPL-3.0-only
// the bar that asks to keep the app open, and the pause while the connection is checked
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const vm = require('node:vm');

function page() {
  const parts = [{ inert: false }, { inert: false }];
  const bar = { hidden: true, textContent: '' };
  const listeners = {};
  const calls = {};
  const working = [];
  const waiting = name => () => {
    calls[name] = Promise.withResolvers();
    return calls[name].promise;
  };
  const context = vm.createContext({
    document: { createElement: () => bar, body: { append: () => {} }, querySelectorAll: () => parts },
    phoneTransport: { work: on => working.push(on) },
    phoneBridge: { require: () => ({ ipcRenderer: { on: (name, listener) => { listeners[name] = listener; } } }) },
    installer: Object.fromEntries(['operate', 'restart', 'unlockSsh', 'restoreSsh', 'forceCloseSsh', 'connect']
      .map(name => [name, waiting(name)])),
  });
  context.window = context;
  vm.runInContext(readFileSync(join(__dirname, '../www/keep-open.js'), 'utf8'), context);
  const event = name => on => listeners['phone:' + name](null, on);
  return { api: context.installer, bar, calls, parts, working,
    checking: event('checking'), searching: event('searching') };
}

test('the bar shows while the head unit is changed, and goes also after an error', async () => {
  const { api, bar, calls } = page();
  for (const [name, args] of [['operate', { operation: 'install' }], ['operate', { operation: 'uninstall' }],
    ['restart'], ['unlockSsh'], ['restoreSsh'], ['forceCloseSsh']]) {
    const answer = api[name](args);
    assert.deepEqual([bar.hidden, bar.textContent], [false, 'Keep this open until it is finished.'], name);
    calls[name].reject(new Error('no'));
    await assert.rejects(answer);
    assert.equal(bar.hidden, true, name);
  }
});

test('the phone is told when a change starts and ends', async () => {
  const { api, calls, working } = page();
  const answer = api.operate({ operation: 'install' });
  assert.deepEqual(working, [true]);
  calls.operate.resolve();
  await answer;
  assert.deepEqual(working, [true, false]);
});

test('the phone works until the last of two changes has ended', async () => {
  const { api, bar, calls, working } = page();
  const install = api.operate({ operation: 'install' });
  const restart = api.restart();
  calls.restart.reject(new Error('Another operation is in progress.'));
  await assert.rejects(restart);
  assert.deepEqual([working, bar.hidden], [[true], false]);
  calls.operate.resolve();
  await install;
  assert.deepEqual([working, bar.hidden], [[true, false], true]);
});

test('a long search says how long it takes, then the bar of a running change comes back', async () => {
  const { api, bar, calls, searching } = page();
  searching(true);
  assert.deepEqual([bar.hidden, bar.textContent], [false, 'Searching for the car. This can take half a minute.']);
  assert.equal(bar.className, '');
  searching(false);
  assert.equal(bar.hidden, true);
  const answer = api.unlockSsh();
  searching(true);
  searching(false);
  assert.deepEqual([bar.textContent, bar.className], ['Keep this open until it is finished.', 'warning']);
  calls.unlockSsh.resolve();
  await answer;
  assert.equal(bar.hidden, true);
});

test('reading asks for nothing', () => {
  const { api, bar } = page();
  api.operate({ operation: 'status' });
  api.connect();
  assert.equal(bar.hidden, true);
});

test('nothing can be pressed while the connection is checked', () => {
  const { bar, checking, parts } = page();
  checking(true);
  assert.deepEqual([bar.hidden, bar.textContent, ...parts.map(({ inert }) => inert)],
    [false, 'Checking the connection…', true, true]);
  checking(false);
  assert.deepEqual([bar.hidden, ...parts.map(({ inert }) => inert)], [true, false, false]);
});
