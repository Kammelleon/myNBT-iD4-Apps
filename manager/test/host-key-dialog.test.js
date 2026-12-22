// SPDX-License-Identifier: GPL-3.0-only
// a modal needs both its deliberate choice and a checked verification box
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { askHostKey } = require('#main/host-key-dialog');
const { fingerprintOf } = require('#nbt/ssh');

const request = {
  action: 'confirm', type: 'ssh-rsa', address: 'test.example:22', fingerprint: fingerprintOf('example'),
};

function mock(t, choose) {
  const parent = { isDestroyed: () => false };
  const sender = { isDestroyed: () => false };
  const BrowserWindow = { fromWebContents: view => view === sender ? parent : null };
  const dialog = { showMessageBox: (window, options) => {
    assert.equal(window, parent);
    assert.equal(options.defaultId, 0);
    assert.equal(options.cancelId, 0);
    assert.ok(options.message.includes(request.address));
    return choose(options);
  } };
  const id = require.resolve('electron');
  require.cache[id] = { loaded: true, exports: { BrowserWindow, dialog } };
  t.after(() => { delete require.cache[id]; });
  return sender;
}

test('cancel, escape or a missing checkbox withhold the password', async t => {
  let reply;
  const sender = mock(t, options => {
    assert.ok(options.detail.includes(request.fingerprint));
    assert.equal(options.checkboxChecked, false);
    return reply;
  });
  for (const response of [0, 1]) {
    for (const checkboxChecked of [true, false]) {
      reply = { response, checkboxChecked };
      assert.equal(await askHostKey(sender, request), response === 1 && checkboxChecked);
    }
  }
});

test('a late approval or a missing owner window cannot confirm a key', async t => {
  const controller = new AbortController();
  const sender = mock(t, ({ signal }) => {
    assert.equal(controller.signal, signal);
    controller.abort();
    return { response: 1, checkboxChecked: true };
  });
  assert.equal(await askHostKey(sender, request, controller.signal), false);
  await assert.rejects(askHostKey(sender, request, controller.signal), /not confirmed/);
  await assert.rejects(askHostKey({}, request), /not confirmed/);
});

test('forgetting is local, explicit and unavailable without a record', async t => {
  const choices = [];
  const sender = mock(t, options => {
    choices.push(options.buttons);
    return { response: 0, checkboxChecked: false };
  });
  const manage = { ...request, action: 'manage' };
  assert.equal(await askHostKey(sender, manage), false);
  assert.equal(await askHostKey(sender, { ...manage, fingerprint: null }), false);
  assert.deepEqual(choices, [['Keep key', 'Forget on this PC'], ['OK']]);
});
