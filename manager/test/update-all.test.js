// SPDX-License-Identifier: GPL-3.0-only
// Update all takes one app after the other and installs each the way the head unit has it
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { inTurn, keptSettings } = require('../src/renderer/update-all');

test('one app after the other, and a failed one does not stop the rest', async () => {
  const events = [];
  const result = await inTurn(['a', 'b', 'c'], async app => {
    events.push('start ' + app);
    await new Promise(resolve => setImmediate(resolve));
    events.push('end ' + app);
    if (app === 'b') throw new Error('no space');
  }, { going: () => true });
  assert.deepEqual(events, ['start a', 'end a', 'start b', 'end b', 'start c', 'end c']);
  assert.deepEqual(result.done, ['a', 'c']);
  assert.deepEqual(result.failed.map(({ app, error }) => [app, error.message]), [['b', 'no space']]);
});

test('a lost connection stops the rest', async () => {
  let connected = true;
  const result = await inTurn(['a', 'b'], async () => {
    connected = false;
    throw new Error('Connection lost');
  }, { going: () => connected });
  assert.equal(result.failed.length, 1);
});

test('what the head unit has wins over what was detected, and that over the default', () => {
  const fields = [{ key: 'engine', value: '' }, { key: 'gear', value: 'auto' }, { key: 'units', value: 'keep' }];
  assert.deepEqual(keptSettings(fields, { engine: 'N55', units: null }, { engine: 'B58', gear: 'manual' }),
    { engine: 'N55', gear: 'manual', units: 'keep' });
});
