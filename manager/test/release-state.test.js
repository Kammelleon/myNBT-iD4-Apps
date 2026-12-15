// SPDX-License-Identifier: GPL-3.0-only
// when the window calls the version on the head unit current, older or another package
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { releaseState, plain } = require('../src/renderer/release-state');

const releases = ['2026.12.14.48-be19f03d', '2026.12.12.45-0a1b2c3d'].map(version => ({ version }));

test('compares the installed version with the release list', () => {
  for (const [installed, state] of [
    ['2026.12.14.48-be19f03d+CLEAN', 'current'], ['2026.12.14.48-be19f03d', 'current'],
    ['2026.12.12.45-0a1b2c3d+CLEAN', 'older'], ['2026.11.30.12-12345678+CLEAN', 'older'],
    ['2026.12.15.49-12345678+CLEAN', 'current'], ['2026.12.13-12345678+CLEAN', 'older'],
    ['2026.12.14', 'other'], ['2026.12.20-12345678+DIRTY', 'other'], ['fixture-1', 'other'],
  ]) assert.equal(releaseState(installed, releases), state, installed);
  assert.equal(releaseState(null, releases), 'none');
  assert.equal(releaseState('2026.12.14', []), 'none');
  assert.equal(plain('2026.12.14.48-be19f03d+DIRTY'), '2026.12.14.48-be19f03d');
});
