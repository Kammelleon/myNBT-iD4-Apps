// SPDX-License-Identifier: GPL-3.0-only
// simulate two Managers and a boot with separate persistent and RAM files
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { exclusive, removal } = require('#nbt/operations');
const { discoverApps } = require('#main/apps');
const { resolve } = require('node:path');
const { PLUGIN, RT, SLOT_LOADED } = require('#nbt/phone/paths');

const quiet = () => {};

function unit() {
  const files = new Set(['/fs/ram3']);
  const calls = [];
  async function execute(text, { check }) {
    calls.push(text);
    if (text === `test ! -d '${RT}' || touch '${RT}/disabled'`) {
      files.add(RT + '/disabled');
      return { code: 0 };
    }
    let code = 0;
    for (const part of text.split(' && ')) {
      const [verb, path] = part.split(" '");
      const name = path.slice(0, -1);
      if (verb === 'ls -a') {
        const inside = [...files].filter(file => file.startsWith(name + '/')).map(file => file.slice(name.length + 1));
        return { code: 0, stdout: Buffer.from(['.', '..', ...inside, ''].join('\n')) };
      }
      const has = files.has(name);
      if (verb === 'mkdir' && has) code = 1;
      else if (verb === 'mkdir' || verb === 'touch') files.add(name);
      else if (verb === 'rm -rf') files.delete(name);
      else if (verb === 'rm -r') {
        code = has ? 0 : 1;
        for (const file of [...files]) if (file === name || file.startsWith(name + '/')) files.delete(file);
      }
      else if (verb === 'rm -f') files.delete(name);
      else if (verb === 'test -L') code = 1;
      else if (verb === 'test ! -e') code = has ? 1 : 0;
      else if (verb.startsWith('test ')) code = has ? 0 : 1;
      else assert.fail(part);
      if (code) break;
    }
    if (check) assert.equal(code, 0, text);
    return { code };
  }
  return { files, calls, execute };
}

test('overlapping writers cannot enter or release the owner lock, including on failure', async () => {
  const head = unit();
  await assert.rejects(exclusive(head, async () => {
    await assert.rejects(exclusive(head, assert.fail, quiet), /Another Manager.*restart/);
    assert.ok(!head.calls.some(cmd => cmd.startsWith('rm -r') || cmd.includes('rmdir')));
    throw new Error('interrupted');
  }, quiet), /interrupted/);
  assert.equal(await exclusive(head, () => 42, quiet), 42);
  assert.equal(head.files.size, 1);
});

for (const [id, app] of discoverApps(resolve(__dirname, '../..'))) {
  test(id + ' retains live files until a reconnect after restart', async () => {
    const head = unit();
    const remote = app.remote(head);
    const paths = remote.paths;
    const directory = paths?.DIRECTORY ?? PLUGIN;
    const manifest = directory + '/' + (paths?.MANIFEST ?? 'NbtAndroidAuto.manifest');
    const library = paths ? paths.managedPath(paths.LIBRARY) : RT + '/slot-a/native_service';
    for (const path of [directory, manifest, library, SLOT_LOADED]) head.files.add(path);
    let cleaned = 0;
    const descriptor = { ...app, uninstall: () => ++cleaned, status: () => ({ installed: false }) };
    const connect = () => removal(descriptor, app.remote(head), quiet);
    assert.ok((await connect().write('uninstall')).restartRequired);
    assert.equal(head.files.has(manifest), false);
    if (!paths) assert.ok(head.files.has(RT + '/disabled'));
    assert.ok(head.files.has(library) && head.files.has(SLOT_LOADED));
    assert.ok((await connect().status()).restartRequired);
    await assert.rejects(connect().write('install', assert.fail), /Restart required/);
    assert.equal(cleaned, 0);
    for (const path of head.files) if (path.startsWith('/fs/ram3/')) head.files.delete(path);
    assert.deepEqual(await connect().status(), { installed: false });
    assert.equal(cleaned, 1);
    assert.equal(await connect().write('install', () => true), true);
  });
}

test('an app installed again before its removal finished is kept', async () => {
  const app = discoverApps(resolve(__dirname, '../..')).get('android-auto-and-carplay');
  const head = unit();
  const manifest = PLUGIN + '/NbtAndroidAuto.manifest';
  for (const path of [PLUGIN, manifest, RT]) head.files.add(path);
  const descriptor = { ...app, uninstall: () => assert.fail('removed'), status: () => ({ installed: true }) };
  const connect = () => removal(descriptor, app.remote(head), quiet);
  await connect().write('uninstall');
  // another installer puts the app back before the Manager connects again, with and without a restart between
  for (const restarted of [false, true]) {
    if (restarted) {
      await connect().write('uninstall');
      for (const path of head.files) if (path.startsWith('/fs/ram3/')) head.files.delete(path);
    }
    head.files.add(manifest);
    assert.deepEqual(await connect().status(), { installed: true });
    assert.ok(head.files.has(manifest));
    assert.ok(![...head.files].some(path => path.includes('mynbt-remove')));
  }
});

test('a restart the user asks for does not count against a page that is proving itself', async () => {
  const head = unit();
  let record = null;
  const execute = (text, options) => text.startsWith('cat ') ?
    { code: record === null ? 1 : 0, stdout: Buffer.from(record ?? '') } : head.execute(text, options);
  const remote = discoverApps(resolve(__dirname, '../..')).get('boost-sport').remote({ execute });
  const { DIRECTORY, LOG, managedPath } = remote.paths;
  const attempt = managedPath('attempt');
  assert.equal(await remote.forgiveStart(), null);
  for (const path of [DIRECTORY, LOG, attempt, managedPath('disabled')]) head.files.add(path);
  record = '1 load: attempt recorded\n';
  assert.equal(await remote.forgiveStart(), null);
  head.files.delete(managedPath('disabled'));
  // the mark is from an earlier start, which did fail
  for (record of [null, '1 skip: USB disable\n']) assert.equal(await remote.forgiveStart(), null);
  assert.ok(head.files.has(attempt));
  record = '1 load: attempt recorded\n';
  const undo = await remote.forgiveStart();
  assert.ok(!head.files.has(attempt));
  await undo();
  assert.ok(head.files.has(attempt));
});

test('a removal that stopped at the empty folder ends on the next connection', async () => {
  const app = discoverApps(resolve(__dirname, '../..')).get('acceleration-timer');
  const head = unit();
  const { DIRECTORY } = app.remote(head).paths;
  const pending = '/var/opt/hmi/data/rw/.mynbt-remove-acceleration-timer';
  const connect = () => removal({ ...app, status: () => ({ installed: head.files.has(DIRECTORY) }) }, app.remote(head), quiet);
  for (const path of [DIRECTORY, DIRECTORY + '/notes', pending]) head.files.add(path);
  // a file the app does not know is named and kept
  await assert.rejects(connect().status(), /Unknown files left in .*AccelerationTimer: notes$/);
  assert.ok(head.files.has(DIRECTORY + '/notes'));
  head.files.delete(DIRECTORY + '/notes');
  assert.deepEqual(await connect().status(), { installed: false });
  assert.ok(!head.files.has(pending));
  assert.equal(await connect().write('install', () => 'installed'), 'installed');
});
