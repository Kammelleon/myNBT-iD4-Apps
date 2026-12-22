// SPDX-License-Identifier: GPL-3.0-only
// key decisions apply to the exact endpoint and survive a restart only after login
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { hostKeys, endpoint } = require('#main/host-keys');
const { fingerprintOf } = require('#nbt/ssh');

const address = { host: 'Test.example', port: 22 };
const key = { type: 'ssh-rsa', fingerprint: fingerprintOf('first') };
const other = { ...key, fingerprint: fingerprintOf('replacement') };
const signal = new AbortController().signal;

async function profile(t) {
  const folder = await fs.mkdtemp(join(tmpdir(), 'mynbt-keys-'));
  t.after(() => fs.rm(folder, { recursive: true, force: true }));
  return folder;
}

test('the prompt uses a bounded address, rejects newlines and excludes credentials', async t => {
  const keys = hostKeys(await profile(t), (_sender, details) => {
    assert.deepEqual(details, { ...key, address: 'test.example:22', action: 'confirm' });
    return false;
  });
  assert.equal(endpoint({ host: '::1', port: 31 }), '[::1]:31');
  for (const host of ['', 'a\nb', '../test', 'bad\0name', 'a'.repeat(254), 'trusted@elsewhere']) {
    assert.throws(() => keys.login({ ...address, host }), /Enter an SSH host/);
  }
  for (const port of ['22', 0, 65536, 1.1]) assert.throws(() => endpoint({ ...address, port }));
  const login = keys.login({ ...address, password: 'secret' });
  await assert.rejects(login.verifyHostKey(key, signal), /not confirmed/);
});

test('confirmation alone does not save a key, a successful login does', async t => {
  const folder = await profile(t);
  const keys = hostKeys(folder, () => true);
  const attempt = keys.login(address);
  assert.equal(await attempt.verifyHostKey(key, signal), true);
  await assert.rejects(attempt.verifyHostKey(other, signal), /changed/);
  assert.deepEqual(await fs.readdir(folder), []);
  await attempt.remember();
  const next = hostKeys(folder, () => assert.fail('known or changed key must not ask'));
  const server = next.login({ ...address, host: 'test.example' });
  assert.equal(await server.verifyHostKey(key, signal), true);
  await assert.rejects(next.login(address).verifyHostKey(other, signal), /changed/);
  const separate = hostKeys(folder, () => false);
  await assert.rejects(separate.login({ ...address, port: 31 }).verifyHostKey(key, signal), /not confirmed/);
});

test('an aborted decision never authorizes or persists the server', async t => {
  const folder = await profile(t);
  const controller = new AbortController();
  const login = hostKeys(folder, () => { controller.abort(); return true; }).login(address);
  await assert.rejects(login.verifyHostKey(key, controller.signal), /not confirmed/);
  assert.deepEqual(await fs.readdir(folder), []);
});

test('forgetting only the chosen local record requires separate confirmation', async t => {
  const folder = await profile(t);
  const store = hostKeys(folder, () => true);
  const login = store.login(address);
  await login.verifyHostKey(key, signal);
  await login.remember();
  const cancel = hostKeys(folder, (_sender, details) => {
    assert.equal(details.action, 'manage');
    assert.equal(details.fingerprint, key.fingerprint);
    return false;
  });
  assert.deepEqual(await cancel.manage(address), { forgotten: false });
  await assert.rejects(store.login(address).verifyHostKey(other, signal), /changed/);
  assert.deepEqual(await store.manage(address), { forgotten: true });
  assert.deepEqual(await store.manage(address), { forgotten: false });
  await assert.rejects(hostKeys(folder, () => false).login(address).verifyHostKey(key, signal), /not confirmed/);
});

test('simultaneous approvals cannot replace a different saved key', async t => {
  const folder = await profile(t);
  const store = hostKeys(folder, () => true);
  const attempts = [store.login(address), store.login(address)];
  await Promise.all(attempts.map((login, i) => login.verifyHostKey([key, other][i], signal)));
  const results = await Promise.allSettled(attempts.map(login => login.remember()));
  assert.equal(results.filter(result => result.status === 'fulfilled').length, 1);
  const winner = results[0].status === 'fulfilled' ? key : other;
  const [name, ...leftovers] = await fs.readdir(join(folder, 'ssh-hosts'));
  assert.deepEqual(leftovers, []);
  const path = join(folder, 'ssh-hosts', name);
  const saved = JSON.parse(await fs.readFile(path, 'utf8'));
  assert.deepEqual(saved, { address: 'test.example:22', fingerprint: winner.fingerprint });
  const strict = hostKeys(folder, () => assert.fail('damaged records must fail closed'));
  for (const bad of ['{', '{}', JSON.stringify({ ...saved, address: 'other:22' })]) {
    await fs.writeFile(path, bad);
    await assert.rejects(strict.login(address).verifyHostKey(winner, signal), /Cannot read/);
  }
});

test('a different key saved during confirmation prevents authentication', async t => {
  const folder = await profile(t);
  const another = hostKeys(folder, () => true).login(address);
  const first = hostKeys(folder, async () => {
    await another.verifyHostKey(other, signal);
    await another.remember();
    return true;
  }).login(address);
  await assert.rejects(first.verifyHostKey(key, signal), /changed/);
});

test('a saved key forgotten during login is never silently recreated', async t => {
  const folder = await profile(t);
  const store = hostKeys(folder, () => true);
  const first = store.login(address);
  await first.verifyHostKey(key, signal);
  await first.remember();
  const known = store.login(address);
  await known.verifyHostKey(key, signal);
  await store.manage(address);
  await assert.rejects(known.remember(), /changed during login/);
  assert.deepEqual(await fs.readdir(join(folder, 'ssh-hosts')), []);
});
