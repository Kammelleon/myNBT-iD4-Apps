// SPDX-License-Identifier: GPL-3.0-only
// install, retain and remove the optional board pairing
const { test } = require('node:test');
const assert = require('node:assert/strict');
const { withMirror, checkOption, stageMirror, applyMirror } = require('#nbt/phone/mirror');
const { refused, readsOnly } = require('#nbt/phone/command-safety');
const { RT } = require('#nbt/phone/paths');

function mock(paired) {
  const calls = [];
  return {
    calls,
    async run(cmd) {
      assert.equal(refused(cmd), null);
      calls.push(cmd);
    },
    async read(cmd) {
      assert.ok(readsOnly(cmd));
      calls.push(cmd);
      return { code: paired ? 0 : 1 };
    },
    async put(data, target, mode) {
      assert.equal(data.length, 16);
      assert.equal(mode, '600');
      calls.push(target);
    },
  };
}

test('fresh pairing writes only into the target slot', async () => {
  const nbt = mock(false);
  const keep = new Set();
  assert.equal(await stageMirror(nbt, 'ab'.repeat(16), 'a', 'b', keep), true);
  assert.deepEqual(nbt.calls, [RT + '/slot-b/mirror.key']);
  assert.ok(keep.has('mirror.key'));
  assert.throws(() => checkOption('1234'));
  assert.throws(() => checkOption({ force: true }));
});

test('updates retain the chosen pairing without fetching its contents', async () => {
  const nbt = mock(true);
  const state = await withMirror(nbt, { installed: true, selected: 'b' });
  assert.equal(state.mirror, true);
  assert.equal(await stageMirror(nbt, true, 'b', 'a', new Set()), true);
  assert.match(nbt.calls.at(-1), /cp .*slot-b\/mirror\.key.*slot-a\/mirror\.key/);
  assert.ok(!nbt.calls.some(cmd => cmd.includes('cat ')));
  await stageMirror(nbt, true, 'a', 'a', new Set());
  assert.match(nbt.calls.at(-1), /^test -s /);
});

test('disabled removes only the target slot option and legacy callers remain unchanged', async () => {
  const nbt = mock(false);
  assert.equal(await stageMirror(nbt, undefined, 'a', 'b', new Set()), undefined);
  assert.equal(nbt.calls.length, 0);
  assert.equal(await stageMirror(nbt, false, 'a', 'b', new Set()), false);
  assert.deepEqual(nbt.calls, [`rm -f '${RT}/slot-b/mirror.key'`]);
  assert.equal((await withMirror(nbt, { installed: true, selected: 'b' })).mirror, false);
});

test('Apply changes writes or removes only the selected slot\'s board code', async () => {
  const calls = [];
  const nbt = {
    async read(cmd) {
      assert.ok(readsOnly(cmd));
      return { code: 0, stdout: Buffer.from(cmd.includes('slot') && !cmd.includes('info') ? 'b\n' : 'running=a\n') };
    },
    async run(cmd) { assert.equal(refused(cmd), null); calls.push(cmd); },
    async put(data, target, mode) { assert.equal(data.length, 16); assert.equal(mode, '600'); calls.push(target); },
  };
  assert.equal(await applyMirror(nbt, 'cd'.repeat(16), () => {}), true);
  assert.equal(await applyMirror(nbt, false, () => {}), false);
  assert.deepEqual(calls, [RT + '/slot-b/mirror.key', `rm -f '${RT}/slot-b/mirror.key'`]);
  await assert.rejects(applyMirror(nbt, true, () => {}), /Nothing to change/);
  await assert.rejects(applyMirror(nbt, "x'; rm -rf /", () => {}), /32-character/);
  assert.equal(calls.length, 2);
});
