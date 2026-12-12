// SPDX-License-Identifier: GPL-3.0-only
// reject invalid executables, swapped files and damaged dependency tables
const { test } = require('node:test');
const assert = require('node:assert/strict');
const { validateHelpers } = require('../helpers');
const { InstallError } = require('#nbt/errors');
const { helper } = require('./helper');

function pair() {
  return { nbt_sport: helper('nbt_sport'), sport_panel: helper('sport_panel') };
}

test('the two i386 programs cannot replace each other', () => {
  const valid = pair();
  validateHelpers(valid);
  assert.throws(() => validateHelpers({ ...valid, sport_panel: valid.nbt_sport }), /Invalid sport_panel/);
  assert.throws(() => validateHelpers({ ...valid, nbt_sport: valid.sport_panel }), /Invalid nbt_sport/);
  assert.throws(() => validateHelpers({ ...valid, nbt_sport: undefined }), /Invalid nbt_sport/);
});

test('reject truncated, foreign and inconsistent program headers', () => {
  const changes = [
    [0, 0], [4, 2], [5, 2], [16, 3], [18, 40], [20, 0], [24, 0], [28, 0xffffffff],
    [32, 0xffffffff], [40, 0], [44, 0], [52 + 16, 4096], [52 + 24, 4], [160, 0],
    [204, 0xffffffff], [216, 0], [432, 0xffffffff], [552 + 24, 8], [592 + 16, 0],
  ];
  for (const [offset, value] of changes) {
    const files = pair();
    files.sport_panel.writeUInt32LE(value, offset);
    assert.throws(() => validateHelpers(files), InstallError, 'offset ' + offset);
  }
  for (const length of [0, 51, 52, 210, 512, 631]) {
    const files = pair();
    files.nbt_sport = files.nbt_sport.subarray(0, length);
    assert.throws(() => validateHelpers(files), /Invalid nbt_sport/);
  }
});

test('runtime symbols, library versions and Sport record names must match the helper', () => {
  for (const text of ['libcpp.so.4', 'clock_gettime', 'boost-sport-did']) {
    const files = pair();
    const pos = files.nbt_sport.indexOf(text);
    assert.notEqual(pos, -1);
    files.nbt_sport[pos] = 88;
    assert.throws(() => validateHelpers(files), /Invalid nbt_sport/);
  }
});
