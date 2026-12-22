// SPDX-License-Identifier: GPL-3.0-only
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { DEFAULTS, parseProfile, profileLine } = require('../../apps/boost-and-torque/installer/dids');

const N55 = { ecu: '12', live: '4205', liveScale: '0.078125', ambient: '4201', ambientScale: '0.0390625' };

test('without values the engine profile is refused, so no install writes a built-in one', () => {
  assert.deepEqual(DEFAULTS, { ecu: '', live: '', liveScale: '', ambient: '', ambientScale: '' });
  assert.throws(() => profileLine(), /not valid/);
  assert.throws(() => profileLine({}), /not valid/);
  assert.throws(() => profileLine({ ...N55, live: '' }), /not valid/);
});

test('a filled control unit can be written and read back', () => {
  assert.equal(profileLine(N55), '12 4205 0.078125 4201 0.0390625\n');
  assert.deepEqual(parseProfile(profileLine(N55)), N55);
  assert.equal(profileLine({ ecu: '1a', live: '5000', liveScale: '1', ambient: '5001', ambientScale: '0.5' }),
    '1a 5000 1 5001 0.5\n');
});

test('values nbt_boost would refuse are never written', () => {
  for (const change of [{ ecu: '0' }, { ecu: '112' }, { live: 'x205' }, { live: '0x42' }, { liveScale: '0' },
    { liveScale: '0.12345678' }, { liveScale: '101' }, { liveScale: '1.' }, { ambient: '4205' }, { ambientScale: '' }]) {
    assert.throws(() => profileLine({ ...N55, ...change }), /not valid|must differ/);
  }
  assert.equal(parseProfile('12 4205 0.078125 4201'), null);
});
