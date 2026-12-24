// SPDX-License-Identifier: GPL-3.0-only
// universal index resolution: verified SGBD indexes, the DID profile they select and the family fallback
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { UNITS, describe, summary } = require('#nbt/identify');
const { profilesFor } = require('#nbt/profiles');
const variants = require('../../platform/ecu-identify/variants.json');

// index -> control unit, each from a car reading or the diagnostic group table T_GRTB
const verified = [
  ['12', '0F1910', 'MEVD172Y', 'MEVD17.2'],
  ['12', '0F13F0', 'MEVD172', 'MEVD17.2'],
  ['12', '0F17B8', 'D73N57E0', 'D73N57E0'],
  ['18', '0F14B0', 'GSB231', '8HP'],
  ['19', '0F1480', 'LMV_01', 'xDrive'],
  ['29', '0F1BD0', 'DSC_10', 'DSC_10'],
];

test('verified indexes resolve to their control unit', () => {
  for (const [ecu, index, table, name] of verified) {
    const unit = describe(ecu, { index });
    assert.equal(unit.status, 'known', index);
    assert.equal(unit.table, table, index);
    assert.equal(unit.name, name, index);
  }
});

test('the N55 engine index selects the MEVD17.2 boost profile', () => {
  const engine = profilesFor([describe('12', { index: '0F1910' })])['12'];
  assert.equal(engine.name, 'MEVD17.2');
  assert.equal(engine.values.boost_abs.did, '4205');
  assert.equal(engine.values.boost_abs.mul, 0.078125);
});

test('a control unit without a DID profile resolves to a name only', () => {
  const dsc = profilesFor([describe('29', { index: '0F1BD0' })])['29'];
  assert.equal(dsc.name, 'DSC_10');
  assert.deepEqual(dsc.values, {});
});

test('an unlisted index falls back to the family named by its address', () => {
  const unit = describe('12', { index: '0F9999' });
  assert.equal(unit.status, 'unknown');
  assert.equal(unit.unit, 'Engine');
  assert.match(summary(unit), /^Engine: unlisted index 0F9999 \(known by address only\)$/);
});

test('an index is matched only at its own diagnostic address', () => {
  assert.equal(describe('12', { index: '0F1BD0' }).status, 'unknown');
  assert.equal(describe('29', { index: '0F1BD0' }).status, 'known');
});

test('every table entry targets a scanned address and a unique index', () => {
  const seen = new Set();
  for (const variant of variants.variants) {
    assert.ok(UNITS.includes(variant.ecu), variant.ecu);
    assert.match(variant.index, /^[0-9A-F]{6}$/, variant.index);
    const key = variant.ecu + ':' + variant.index;
    assert.ok(!seen.has(key), 'duplicate ' + key);
    seen.add(key);
    assert.ok(variant.table && variant.name, key);
  }
});
