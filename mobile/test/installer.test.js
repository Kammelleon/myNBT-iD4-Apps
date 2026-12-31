// SPDX-License-Identifier: GPL-3.0-only
// the Manager's preload.js over the phone's transport
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join, resolve } = require('node:path');
const { test } = require('node:test');
const vm = require('node:vm');

const ROOT = resolve(__dirname, '../..');
const read = name => readFileSync(join(ROOT, name), 'utf8');

function page(send) {
  let deliver;
  const context = vm.createContext({ phoneTransport: { send, onMessage: listener => { deliver = listener; } } });
  vm.runInContext(read('mobile/www/installer.js'), context);
  vm.runInContext(`(require => {${read('manager/src/main/preload.js')}\n})(phoneBridge.require)`, context);
  return { installer: context.installer, deliver: message => deliver(message) };
}

test('answers reach their own request, in any order', async () => {
  const sent = [];
  const { installer, deliver } = page(async message => sent.push(message));
  const [adapters, state] = [installer.adapters(), installer.sshState({ localAddress: 'x' })];
  assert.deepEqual(sent.map(({ channel }) => channel), ['installer:adapters', 'installer:ssh-state']);
  assert.equal(sent[1].args.localAddress, 'x');
  deliver({ kind: 'reply', id: sent[1].id, value: 'state' });
  deliver({ kind: 'reply', id: sent[0].id, value: 'adapters' });
  assert.deepEqual([await adapters, await state], ['adapters', 'state']);
});

test('an error of the Manager and one of the transport reject the request', async () => {
  const { installer, deliver } = page(async ({ id }) => deliver({ kind: 'reply', id, error: 'Not connected.' }));
  await assert.rejects(installer.restart(), /Not connected\./);
  const broken = page(async () => { throw new Error('Node is gone.'); });
  await assert.rejects(broken.installer.restart(), /Node is gone\./);
});

test('events reach every listener', () => {
  const { installer, deliver } = page(async () => {});
  const lines = [];
  installer.onLog(line => lines.push('a ' + line));
  installer.onLog(line => lines.push('b ' + line));
  deliver({ kind: 'event', name: 'installer:log', data: 'hello' });
  assert.deepEqual(lines, ['a hello', 'b hello']);
});
