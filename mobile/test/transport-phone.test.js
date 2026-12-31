// SPDX-License-Identifier: GPL-3.0-only
// what the page tells the phone's system before a request goes to Node
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const vm = require('node:vm');

function page(platform, refuse) {
  const calls = [];
  const Capacitor = {
    getPlatform: () => platform, addListener: () => {},
    nativePromise: async (plugin, name, args) => {
      if (name === 'isReady') return { ready: true };
      const said = { useAdapter: 'use ' + args?.address, setStyle: 'style ' + args?.style,
        windowColour: 'window ' + args?.colour };
      calls.push(said[name] ?? name);
      if (name === refuse) throw new Error('no');
      return {};
    },
  };
  const context = vm.createContext({ Capacitor, document: {},
    getComputedStyle: () => ({ getPropertyValue: () => ' #161615' }) });
  context.window = context;
  vm.runInContext(readFileSync(join(__dirname, '../www/transport-phone.js'), 'utf8'), context);
  return { calls, setStatusBar: context.phoneTransport.setStatusBar,
    send: args => context.phoneTransport.send({ kind: 'request', id: 1, args }) };
}

test('Android gets the chosen adapter before Node uses it, and none for Automatic', async () => {
  const { calls, send } = page('android');
  await send({ localAddress: '169.254.10.20' });
  await send({ localAddress: undefined });
  await send({ operation: 'status' });
  assert.deepEqual(calls, ['use 169.254.10.20', 'send', 'use ', 'send', 'send']);
});

test('a refused adapter does not hold the request back', async () => {
  const { calls, send } = page('android', 'useAdapter');
  await send({ localAddress: '169.254.10.20' });
  assert.deepEqual(calls, ['use 169.254.10.20', 'send']);
});

test('an iPhone is not asked', async () => {
  const { calls, send } = page('ios');
  await send({ localAddress: '169.254.10.20' });
  assert.deepEqual(calls, ['send']);
});

test('the window of Android takes the colour of the page after the signs of the status bar', async () => {
  const { calls, setStatusBar } = page('android');
  await setStatusBar('dark');
  assert.deepEqual(calls, ['style DARK', 'window #161615']);
});

test('an iPhone only gets the signs of the status bar', async () => {
  const { calls, setStatusBar } = page('ios');
  await setStatusBar('light');
  assert.deepEqual(calls, ['style LIGHT']);
});
