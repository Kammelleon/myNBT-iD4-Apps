// SPDX-License-Identifier: GPL-3.0-only
// which tables the window takes from a detection and which it leaves
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { useDetected } = require('../src/renderer/detected-tables.js');

const NONE = { 12: '', 18: '' };

test('detection fills tables nobody has chosen', () => {
  assert.deepEqual(useDetected(NONE, { 12: 'S55', 18: 'GSB231' }, NONE),
    { values: { 12: 'S55', 18: 'GSB231' }, replaced: [], changed: true });
});

test('the table of another engine gives way to the detected one and is named', () => {
  const current = { 12: 'D73N57E0', 18: 'GKEB23TU', units: 'imperial' };
  assert.deepEqual(useDetected(current, { 12: 'D70BX7A0', 18: 'GKEB23TU' }, NONE),
    { values: { 12: 'D70BX7A0', 18: 'GKEB23TU', units: 'imperial' }, replaced: ['D73N57E0'], changed: true });
  assert.equal(current[12], 'D73N57E0');
});

test('the right table already in place asks for no new installation', () => {
  const current = { 12: 'D70BX7A0', 18: '' };
  assert.deepEqual(useDetected(current, { 12: 'D70BX7A0' }, NONE), { values: current, replaced: [], changed: false });
});

test('a choice stays when the control unit did not answer or has no table here', () => {
  const current = { 12: 'MEVD172Y', 18: 'GSB231' };
  assert.deepEqual(useDetected(current, { 12: '' }, NONE), { values: current, replaced: [], changed: false });
});
