// SPDX-License-Identifier: GPL-3.0-only
// what the window learns about the two phone package slots
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { RT, SLOT_LOADED, REQUIRED } = require('#nbt/phone/paths');
const { PhoneRemote } = require('#nbt/phone/remote');
const { refused, readsOnly } = require('#nbt/phone/command-safety');
const { readSlots } = require('#nbt/phone/slots');

// files: path -> text on the pretend head unit; every command has to be one that only reads
function headUnit(files) {
  const has = path => files[path] !== undefined || Object.keys(files).some(name => name.startsWith(path + '/'));
  const check = part => {
    const [, not, , path] = /^test (! )?(-[def]) '([^']+)'$/.exec(part);
    return has(path) !== Boolean(not);
  };
  return new PhoneRemote({
    async execute(command) {
      assert.equal(refused(command), null);
      assert.ok(readsOnly(command), command);
      const path = /^cat '([^']+)'$/.exec(command)?.[1];
      const ok = path ? files[path] !== undefined : command.split(' && ').every(check);
      return { code: ok ? 0 : 1, stdout: Buffer.from(path && ok ? files[path] : ''), stderr: Buffer.alloc(0) };
    },
  });
}

const slot = (name, version) => ({ ...Object.fromEntries(REQUIRED.map(file => [`${RT}/slot-${name}/${file}`, 'x'])),
  [`${RT}/slot-${name}/version`]: version + '\n' });

test('both slots are read with their version, and the running one is in use', async () => {
  const nbt = headUnit({ ...slot('a', 'v1+CLEAN'), ...slot('b', 'v2+CLEAN'), [`${RT}/slot-b/installing`]: '' });
  assert.deepEqual(await readSlots(nbt, 'a'), [
    { slot: 'a', inUse: true, state: 'ready', version: 'v1+CLEAN' },
    { slot: 'b', inUse: false, state: 'incomplete', version: 'v2+CLEAN' },
  ]);
});

test('a slot the loader says it loaded is in use even when the running slot is not known', async () => {
  const nbt = headUnit({ ...slot('b', 'v2'), [SLOT_LOADED]: 'b 12-345\n' });
  assert.deepEqual(await readSlots(nbt, null), [
    { slot: 'a', inUse: false, state: 'empty', version: null },
    { slot: 'b', inUse: true, state: 'ready', version: 'v2' },
  ]);
});
