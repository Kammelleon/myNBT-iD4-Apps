// SPDX-License-Identifier: GPL-3.0-only
// every message of the page gets an answer, also when a handler fails
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { pageMessages } = require('../node/messages');

function start(call, refresh = async () => {}) {
  const [posted, failures, answered] = [[], [], []];
  const heard = pageMessages({ post: message => posted.push(message), refresh,
    native: { answer: message => answered.push(message.id) },
    app: { call, journal: { failure: (_text, error) => failures.push(error.message) } } });
  return { answered, failures, heard, posted };
}

test('a handler that fails outside its own checks still answers the page', async () => {
  const { failures, heard, posted } = start(async () => { throw new Error('EIO: read'); });
  await heard({ kind: 'request', id: 4, channel: 'installer:connect' });
  assert.deepEqual(posted, [{ kind: 'reply', id: 4, error: 'EIO: read' }]);
  assert.deepEqual(failures, ['EIO: read']);
});

test('requests go to the app, answers of the phone to the one who asked', async () => {
  const calls = [];
  const { answered, heard, posted } = start(async message => calls.push(message.id));
  await heard({ kind: 'request', id: 1 });
  await heard({ kind: 'answer', id: 'a' });
  assert.deepEqual([calls, answered, posted], [[1], ['a'], []]);
});
