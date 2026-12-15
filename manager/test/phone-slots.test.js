// SPDX-License-Identifier: GPL-3.0-only
// what the window learns about the two phone package slots
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { RT, PLUGIN, SLOT_FILE, SLOT_INFO, SLOT_LOADED, MAIN, REQUIRED } = require('#nbt/phone/paths');
const { PhoneRemote } = require('#nbt/phone/remote');
const { refused, readsOnly } = require('#nbt/phone/command-safety');
const { readSlots, selectSlot, removeSlot } = require('#nbt/phone/slots');

// files: path -> text on the pretend head unit; every command has to be one that only reads, unless changes are kept
function headUnit(files, changes) {
  const has = path => files[path] !== undefined || Object.keys(files).some(name => name.startsWith(path + '/'));
  const check = part => part.replace(/^test /, '').split(' -o ').some(one => {
    const [, not, path] = /^(! )?-[def] '([^']+)'$/.exec(one);
    return has(path) !== Boolean(not);
  });
  const done = { code: 0, stdout: Buffer.alloc(0), stderr: Buffer.alloc(0) };
  const change = command => {
    changes.push(command);
    const folder = /^rm -rf '([^']+)' && test ! -e '\1'$/.exec(command)?.[1];
    for (const name of Object.keys(files)) if (folder && name.startsWith(folder + '/')) delete files[name];
    return done;
  };
  return new PhoneRemote({
    async execute(command) {
      assert.equal(refused(command), null);
      if (changes && !readsOnly(command)) return change(command);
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
    { slot: 'a', active: true, inUse: true, state: 'ready', starts: true, version: 'v1+CLEAN' },
    { slot: 'b', active: false, inUse: false, state: 'incomplete', starts: false, version: 'v2+CLEAN' },
  ]);
});

test('a slot the loader says it loaded is in use even when the running slot is not known', async () => {
  const nbt = headUnit({ ...slot('b', 'v2'), [SLOT_LOADED]: 'b 12-345\n' });
  assert.deepEqual(await readSlots(nbt, null), [
    { slot: 'a', active: false, inUse: false, state: 'empty', starts: false, version: null },
    { slot: 'b', active: false, inUse: true, state: 'ready', starts: true, version: 'v2' },
  ]);
});

test('removing the selected slot selects the other one, then deletes the main library before the rest', async () => {
  const changes = [];
  const nbt = headUnit({ ...slot('a', 'v1'), ...slot('b', 'v2'), [SLOT_FILE]: 'b\n', [SLOT_INFO]: 'running=a\n' }, changes);
  nbt.put = async (data, path) => { changes.push(`${path}=${data}`); };
  await removeSlot(nbt, 'b', () => {});
  assert.deepEqual(changes, [SLOT_FILE + '=a\n', `rm -f '${RT}/slot-b/${MAIN}'`,
    `rm -rf '${RT}/slot-b' && test ! -e '${RT}/slot-b'`]);
  assert.deepEqual((await readSlots(nbt, 'a')).map(({ state }) => state), ['ready', 'empty']);
});

test('the running slot and the only complete slot are not removed', async () => {
  const changes = [];
  const both = { ...slot('a', 'v1'), ...slot('b', 'v2'), [SLOT_FILE]: 'a\n', [PLUGIN + '/libNbtAndroidAuto.so']: 'x' };
  await assert.rejects(removeSlot(headUnit({ ...both, [SLOT_INFO]: 'running=a\n' }, changes), 'a', () => {}), /running phone slot/);
  await assert.rejects(removeSlot(headUnit(both, changes), 'b', () => {}), /Cannot identify/);
  const damaged = { ...both, [SLOT_INFO]: 'running=none\n', [`${RT}/slot-b/installing`]: '' };
  await assert.rejects(removeSlot(headUnit(damaged, changes), 'a', () => {}), /no complete version/);
  await assert.rejects(removeSlot(headUnit(both, changes), '../x', () => {}), /Invalid slot/);
  assert.deepEqual(changes, []);
});

test('selecting a slot writes only the slot file, and only for a slot that can start', async () => {
  const files = { ...slot('a', 'v1'), ...slot('b', 'v2'), [SLOT_FILE]: 'a\n', [SLOT_INFO]: 'running=a\n' };
  const select = async (chosen, more = {}) => {
    const changes = [];
    const nbt = headUnit({ ...files, ...more }, changes);
    nbt.put = async (data, path) => { changes.push(`${path}=${data}`); };
    await selectSlot(nbt, chosen, () => {});
    return changes;
  };
  assert.deepEqual(await select('b', { [`${RT}/slot-b/proven`]: '' }), [SLOT_FILE + '=b\n']);
  // the running slot is still proving itself
  assert.deepEqual(await select('a', { [`${RT}/slot-a/unproven`]: '' }), [SLOT_FILE + '=a\n']);
  await assert.rejects(select('b', { [`${RT}/slot-b/installing`]: '' }), /no complete version/);
  // the mark of a failed start is also what an interrupted install leaves
  await assert.rejects(select('b', { [`${RT}/slot-b/unproven`]: '' }), /failed to start.*Install/);
});

test('the only version that can start is not removed', async () => {
  const both = { ...slot('a', 'v1'), ...slot('b', 'v2'), [SLOT_FILE]: 'b\n', [SLOT_INFO]: 'running=none\n' };
  const starts = async files => (await readSlots(headUnit({ ...both, ...files }), null))[1].starts;
  const b = name => `${RT}/slot-b/${name}`;
  assert.equal(await starts({ [b('unproven')]: '' }), false);
  assert.equal(await starts({ [b('state')]: '12-34 0 1 0\n' }), false);
  assert.equal(await starts({ [b('state')]: 'damaged' }), false);
  assert.equal(await starts({ [b('state')]: '', [b('proven')]: '' }), false);
  assert.equal(await starts({ [b('state')]: '12-34 1 1 0\n' }), true);
  assert.equal(await starts({ [b('state')]: '- 0 0 0\n' }), true);
  assert.equal(await starts({ [b('state')]: '12-34 0 1 0\n', [b('proven')]: '' }), true);
  const changes = [];
  await assert.rejects(removeSlot(headUnit({ ...both, [b('unproven')]: '' }, changes), 'a', () => {}), /failed to start/);
  const fresh = { ...both, [b('unproven')]: '', [SLOT_INFO]: 'running=b\n' };
  await assert.rejects(removeSlot(headUnit(fresh, changes), 'a', () => {}), /two minutes/);
  assert.deepEqual(changes, []);
});
