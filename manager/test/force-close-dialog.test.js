// SPDX-License-Identifier: GPL-3.0-only
// the forced Close SSH confirmation needs a deliberate choice and a checked box, and keeps the VIN native
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { askForceClose } = require('#main/force-close-dialog');

const details = { vin: 'WBAXX1234567890AB', address: '169.254.199.99:22' };

function mock(t, choose) {
  const parent = { isDestroyed: () => false };
  const sender = { isDestroyed: () => false };
  const BrowserWindow = { fromWebContents: view => view === sender ? parent : null };
  const dialog = { showMessageBox: (window, options) => {
    assert.equal(window, parent);
    assert.equal(options.defaultId, 0);
    assert.equal(options.cancelId, 0);
    assert.ok(options.message.includes(details.vin));
    return choose(options);
  } };
  const id = require.resolve('electron');
  require.cache[id] = { loaded: true, exports: { BrowserWindow, dialog } };
  t.after(() => { delete require.cache[id]; });
  return sender;
}

test('only Close SSH with the box ticked confirms; anything else cancels', async t => {
  for (const [response, checkboxChecked, expected] of [[1, true, true], [1, false, false], [0, true, false], [0, false, false]]) {
    const sender = mock(t, () => ({ response, checkboxChecked }));
    assert.equal(await askForceClose(sender, details), expected);
  }
});

test('a missing owner window or an aborted signal cannot confirm', async t => {
  const sender = mock(t, () => ({ response: 1, checkboxChecked: true }));
  const controller = new AbortController();
  controller.abort();
  assert.equal(await askForceClose(sender, details, controller.signal), false);
  assert.equal(await askForceClose({}, details), false);
});
