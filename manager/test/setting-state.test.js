// SPDX-License-Identifier: GPL-3.0-only
// the words next to a setting in the window
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { settingState } = require('../src/renderer/setting-state.js');

const ENGINE = { key: '12', options: [{ value: '', label: 'Not selected' }, { value: 'S55', label: 'S55' }] };
const UNITS = { key: 'units', options: [{ value: 'automatic', label: 'Automatic' }, { value: 'metric', label: 'Metric' }] };
const found = (table, replaced = {}) => ({ settings: { 12: table }, replaced });

test('nothing is said about a setting that nothing is known about', () => {
  assert.deepEqual(settingState(ENGINE, { chosen: '' }), { text: '' });
  assert.deepEqual(settingState(UNITS, { chosen: 'metric', saved: 'metric', suggestion: found('S55') }), { text: '' });
});

test('the detected table is confirmed, with the one it took the place of', () => {
  assert.deepEqual(settingState(ENGINE, { chosen: 'S55', suggestion: found('S55') }), { text: 'Detected', tone: 'good' });
  assert.deepEqual(settingState(ENGINE, { chosen: 'S55', saved: 'D73N57E0', suggestion: found('S55', { 12: 'D73N57E0' }) }),
    { text: 'Detected, was D73N57E0', tone: 'good' });
});

test('another choice offers the detected table', () => {
  assert.deepEqual(settingState(ENGINE, { chosen: '', suggestion: found('S55') }), { text: 'Use detected: S55', use: 'S55' });
});

test('a control unit without values here is named', () => {
  const none = { chosen: '', suggestion: found('') };
  assert.deepEqual(settingState(ENGINE, { ...none, unit: { status: 'known', name: 'MSV90' } }),
    { text: 'No values for MSV90', tone: 'bad' });
  assert.deepEqual(settingState(ENGINE, { ...none, unit: { status: 'unknown', index: '0F1234' } }),
    { text: 'Unknown unit 0F1234', tone: 'bad' });
});

test('a choice that is not on the head unit yet shows what is there', () => {
  assert.deepEqual(settingState(UNITS, { chosen: 'automatic', saved: 'metric' }), { text: 'On the NBT: Metric' });
  assert.deepEqual(settingState(ENGINE, { chosen: '', saved: 'S55' }), { text: 'On the NBT: S55' });
});

const PRICE = { key: 'price', amount: { lowest: 50, highest: 300, unit: '€ per litre' } };

test('an amount shows its unit, what is on the head unit, or the range when it does not fit', () => {
  assert.deepEqual(settingState(PRICE, { chosen: '145' }), { text: '€ per litre' });
  assert.deepEqual(settingState(PRICE, { chosen: '', saved: '' }), { text: '€ per litre' });
  assert.deepEqual(settingState(PRICE, { chosen: '145', saved: '147' }), { text: 'On the NBT: 1.47' });
  assert.deepEqual(settingState(PRICE, { chosen: '145', saved: '' }), { text: 'On the NBT: not set' });
  for (const chosen of ['49', '14500', 'abc']) {
    assert.deepEqual(settingState(PRICE, { chosen, saved: '147' }), { text: '0.50 to 3.00 € per litre', tone: 'bad' });
  }
});
