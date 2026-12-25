// SPDX-License-Identifier: GPL-3.0-only
// new apps and the ones that changed last come first in the window
const assert = require('node:assert/strict');
const { resolve } = require('node:path');
const { test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { inOrder } = require('../src/renderer/app-order');

const ids = apps => apps.map(({ id }) => id);
const app = (id, order, changed, more) => ({ id, order, changed, ...more });

test('a new app leads, then the last change counts, and app.json decides within an hour', () => {
  const apps = [app('phone', 1, '2026-12-20T10:00:00+01:00', { releases: {} }), app('dials', 2, '2026-12-24T10:28:00+01:00'),
    app('timer', 3, '2026-12-24T10:27:58+01:00'), app('oil', 8, '2026-12-25T09:26:00+01:00'),
    app('drive', 10, '2026-12-25T09:25:00+01:00'), app('filter', 11, '2026-12-24T20:15:00+01:00', { isNew: true })];
  assert.deepEqual(ids(inOrder(apps)), ['filter', 'oil', 'drive', 'dials', 'timer', 'phone']);
  // an app from its own project moves up with that project's newest release
  const published = ({ releases }) => releases && '2026-12-24T20:08:07Z';
  assert.deepEqual(ids(inOrder(apps, published)), ['filter', 'oil', 'drive', 'phone', 'dials', 'timer']);
  assert.deepEqual(ids(apps), ['phone', 'dials', 'timer', 'oil', 'drive', 'filter']);
});

test('apps without a date keep the order of app.json at the end', () => {
  const apps = [app('a', 1), app('b', 2, 'soon'), app('c', 3, '2026-12-01T00:00:00Z')];
  assert.deepEqual(ids(inOrder(apps)), ['c', 'a', 'b']);
});

test('an app is new in the version its app.json names, and every app has the moment of its last change', () => {
  const root = resolve(__dirname, '../..');
  const { version } = require('../../package.json');
  for (const [id, { isNew, changed, order }] of discoverApps(root)) {
    const { since } = require(`../../apps/${id}/app.json`);
    assert.equal(isNew, since === version, id);
    assert.ok(since === undefined || /^\d+\.\d+\.\d+$/.test(since), id);
    assert.ok(Date.parse(changed) > 0 && Number.isInteger(order), id);
  }
});
