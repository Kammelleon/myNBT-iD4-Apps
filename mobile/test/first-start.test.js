// SPDX-License-Identifier: GPL-3.0-only
// nothing uses the network before the disclaimer is accepted, and a "no" about the car reaches no car
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { consentGate } = require('../node/consent-gate');

function phone(accepted) {
  const state = { accepted };
  const ran = [];
  const wrap = consentGate({ read: async () => state.accepted });
  const names = ['initialize', 'adapters', 'consent', 'releases', 'update-check', 'ssh-state', 'connect', 'download'];
  const call = Object.fromEntries(names.map(name => [name, wrap('installer:' + name, async () => {
    ran.push(name);
    if (name === 'consent') state.accepted = true;
    return { value: name };
  })]));
  return { call, ran };
}
const turn = () => new Promise(setImmediate);

test('before the disclaimer GitHub waits and the car is refused', async () => {
  const { call, ran } = phone(false);
  await call.initialize();
  await call.adapters();
  const held = [call.releases(), call['update-check']()];
  for (const name of ['ssh-state', 'connect', 'download']) {
    assert.deepEqual(await call[name](), { error: 'Accept the disclaimer first.' });
  }
  await turn();
  assert.deepEqual(ran, ['initialize', 'adapters']);
  await call.consent();
  assert.deepEqual(await Promise.all(held), [{ value: 'releases' }, { value: 'update-check' }]);
  assert.deepEqual(await call['ssh-state'](), { value: 'ssh-state' });
});

test('a disclaimer accepted earlier lets everything through', async () => {
  const { call } = phone(true);
  assert.deepEqual(await call.releases(), { value: 'releases' });
  assert.deepEqual(await call.connect(), { value: 'connect' });
});

test('a consent that failed opens nothing', async () => {
  const wrap = consentGate({ read: async () => false });
  await wrap('installer:consent', async () => ({ error: 'Tick all the boxes first.' }))();
  const connect = wrap('installer:connect', async () => ({ value: 1 }));
  assert.deepEqual(await connect(), { error: 'Accept the disclaimer first.' });
});
