// SPDX-License-Identifier: GPL-3.0-only
// the app list with pictures and dates that the caller supplies
const assert = require('node:assert/strict');
const { resolve } = require('node:path');
const { test } = require('node:test');
const { discoverApps } = require('#main/apps');

const root = resolve(__dirname, '../..');

test('pictures and dates come from the caller', () => {
  const apps = discoverApps(root, { picture: file => 'pictures/' + file, dates: () => ({ 'g-force': '2026-01-02' }) });
  assert.ok(apps.size > 5);
  for (const { image, styles = [] } of apps.values()) {
    for (const link of [image, ...styles.map(style => style.image)]) assert.match(link, /^pictures\/docs\/images\//);
  }
  assert.equal(apps.get('g-force').updated, '2026-01-02');
  assert.equal(apps.get('boost-and-torque').updated, undefined);
});

test('pictures are file links by default', () => {
  assert.match(discoverApps(root).get('g-force').image, /^file:\/\/.*\/docs\/images\/g-force/);
});
