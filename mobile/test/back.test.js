// SPDX-License-Identifier: GPL-3.0-only
// Android's Back key: closes a dialog, then the open app page, and only then leaves the app
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const vm = require('node:vm');

function page({ dialogs = [], changing = false, onAppPage = false } = {}) {
  const seen = [];
  const found = {
    '#keep-open': { hidden: !changing },
    '#back': { checkVisibility: () => onAppPage, click: () => seen.push('list') },
  };
  const context = vm.createContext({ Event, document: {
    querySelector: name => found[name],
    querySelectorAll: () => dialogs.map(({ name, stays }) => ({
      dispatchEvent: event => event.type === 'cancel' && event.cancelable && !stays,
      close: () => seen.push(name),
    })),
  } });
  context.window = context;
  vm.runInContext(readFileSync(join(__dirname, '../www/back.js'), 'utf8'), context);
  return { back: context.phoneBack, seen };
}

test('Back closes only the last opened dialog', () => {
  const { back, seen } = page({ dialogs: [{ name: 'first' }, { name: 'last' }], onAppPage: true });
  assert.equal(back(), true);
  assert.deepEqual(seen, ['last']);
});

test('a dialog that needs an answer stays', () => {
  const { back, seen } = page({ dialogs: [{ name: 'disclaimer', stays: true }] });
  assert.equal(back(), true);
  assert.deepEqual(seen, []);
});

test('Back goes from the page of an app to the list', () => {
  const { back, seen } = page({ onAppPage: true });
  assert.equal(back(), true);
  assert.deepEqual(seen, ['list']);
});

test('Back does nothing while the head unit is changed', () => {
  const { back, seen } = page({ changing: true, onAppPage: true });
  assert.equal(back(), true);
  assert.deepEqual(seen, []);
});

test('Back leaves the app from the list', () => {
  assert.equal(page().back(), false);
});
