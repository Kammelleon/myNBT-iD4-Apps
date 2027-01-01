// SPDX-License-Identifier: GPL-3.0-only
// amounts as people type them
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { fits, read, show } = require('../src/renderer/amount');

test('a point, a comma, one digit or the three of a filling station all give cents', () => {
  const typed = { '1.45': '145', '1,45': '145', ' 1.5 ': '150', '2': '200', '1.459': '146', '1.454': '145', '1.': '100', '': '' };
  for (const [text, value] of Object.entries(typed)) assert.equal(read(text), value, text);
});

test('anything else stays as typed and does not fit', () => {
  for (const text of ['abc', '1.45 €', '-1.45', '1.4.5', '1e2']) {
    assert.equal(read(text), text);
    assert.equal(show(text), text);
    assert.ok(!fits({ lowest: 50, highest: 300 }, read(text)), text);
  }
});

test('what is shown reads back as the same value', () => {
  for (let cents = 0; cents <= 400; ++cents) assert.equal(read(show(String(cents))), String(cents));
  assert.ok(fits({ lowest: 50, highest: 300 }, '') && fits({ lowest: 50, highest: 300 }, '300'));
  assert.ok(!fits({ lowest: 50, highest: 300 }, '301'));
});
