// SPDX-License-Identifier: GPL-3.0-only
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { restartHeadUnit, RESET_COMMAND } = require('#nbt/restart');

function session(answer) {
  const sent = [];
  return { sent, execute: async command => { sent.push(command); return answer(); } };
}

test('restart runs nbt_reset on the head unit and nothing else', async () => {
  const head = session(() => ({ code: 0, stdout: Buffer.alloc(0), stderr: Buffer.alloc(0) }));
  await restartHeadUnit(head, undefined, () => {});
  assert.deepEqual(head.sent, [RESET_COMMAND]);
  assert.match(RESET_COMMAND, /nbt_reset$/);
  assert.doesNotMatch(RESET_COMMAND, /shutdown/);
});

test('a dropped connection while nbt_reset runs counts as restarted', async () => {
  const head = session(() => { throw new Error('SSH error: Connection lost.'); });
  await restartHeadUnit(head, undefined, () => {});
});

test('a refused reset is reported', async () => {
  const head = session(() => ({ code: 2, stdout: Buffer.from('refused'), stderr: Buffer.alloc(0) }));
  await assert.rejects(restartHeadUnit(head, undefined, () => {}), /nbt_reset failed \(2\): refused/);
});
