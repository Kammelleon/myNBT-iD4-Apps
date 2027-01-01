// SPDX-License-Identifier: GPL-3.0-only
// the clock and the battery of the phone stay readable on a light and on a dark page
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const vm = require('node:vm');

test('the status bar follows the page, from the start and after a change', () => {
  const sent = [];
  const document = Object.assign(new EventTarget(), { documentElement: { dataset: { theme: 'dark' } } });
  const phoneTransport = { setStatusBar: theme => sent.push(theme) };
  const page = vm.createContext({ document, phoneTransport });
  vm.runInContext(readFileSync(join(__dirname, '../www/status-bar.js'), 'utf8'), page);
  document.documentElement.dataset.theme = 'light';
  document.dispatchEvent(new Event('appearance'));
  assert.deepEqual(sent, ['dark', 'light']);
});
