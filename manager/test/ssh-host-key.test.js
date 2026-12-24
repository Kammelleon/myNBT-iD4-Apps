// SPDX-License-Identifier: GPL-3.0-only
// observe on a loopback SSH server when authentication can start
const assert = require('node:assert/strict');
const { createHash, generateKeyPairSync } = require('node:crypto');
const { once } = require('node:events');
const { test } = require('node:test');
const { setImmediate: nextTurn } = require('node:timers/promises');
const { Server, utils } = require('ssh2');
const { InstallError } = require('#nbt/errors');
const { connect, fingerprintOf } = require('#nbt/ssh');

// ssh2 now and then writes a key that it cannot read back
function hostPair() {
  for (;;) {
    const pair = utils.generateKeyPairSync('ed25519');
    if (!(utils.parseKey(pair.private) instanceof Error)) return pair;
  }
}

async function localServer(t, pair = hostPair()) {
  const host = '127.0.0.1';
  const raw = utils.parseKey(pair.private).getPublicSSH();
  const fingerprint = 'SHA256:' + createHash('sha256').update(raw).digest('base64').slice(0, 43);
  const attempts = [];
  const logs = [];
  const peers = new Set();
  const server = new Server({ hostKeys: [pair.private] }, peer => {
    peers.add(peer);
    peer.once('close', () => peers.delete(peer));
    peer.on('error', () => {});
    peer.on('authentication', request => {
      attempts.push(request.method);
      request.accept();
    });
  });
  server.listen(0, host);
  await once(server, 'listening');
  t.after(() => new Promise(resolve => {
    server.close(resolve);
    for (const peer of peers) peer.end();
  }));
  const address = { host, port: server.address().port, user: 'tester', password: 'local-test-only' };
  return {
    attempts, logs, fingerprint,
    login: verifyHostKey => connect({ ...address, verifyHostKey }, text => logs.push(text)),
    disconnect: () => { for (const peer of peers) peer.end(); },
  };
}

test('only an explicit decision on the full host key allows password authentication', async t => {
  const server = await localServer(t);
  const answer = Promise.withResolvers();
  const asked = Promise.withResolvers();
  const pending = server.login(key => {
    asked.resolve(key);
    return answer.promise;
  });
  assert.deepEqual(await asked.promise, { type: 'ssh-ed25519', fingerprint: server.fingerprint });
  await nextTurn();
  assert.deepEqual(server.attempts, []);
  answer.resolve(true);
  const session = await pending;
  session.close();
  assert.deepEqual(server.attempts, ['password']);
  assert.doesNotMatch(server.logs.join(' '), /SHA256:|ssh-ed25519|local-test-only/);
});

test('the RSA identity generated for each QNX image matches the SSH handshake', async t => {
  const { privateKey } = generateKeyPairSync('rsa', { modulusLength: 2048 });
  const hostKey = privateKey.export({ type: 'pkcs1', format: 'pem' });
  const pinned = fingerprintOf(utils.parseKey(hostKey).getPublicSSH());
  const server = await localServer(t, { private: hostKey });
  const session = await server.login(key => key.type === 'ssh-rsa' && key.fingerprint === pinned);
  session.close();
  assert.deepEqual(server.attempts, ['password']);
});

test('without a verifier no login is attempted', async t => {
  const server = await localServer(t);
  await assert.rejects(server.login(), /host key verification is required/);
  assert.deepEqual(server.attempts, []);
});

test('a denied, unknown or ambiguous host key stops authentication', async t => {
  const server = await localServer(t);
  for (const result of [false, undefined, 'true', 1]) {
    await assert.rejects(server.login(async () => {
      await nextTurn();
      return result;
    }), /host key was not accepted/);
  }
  assert.deepEqual(server.attempts, []);
});

test('a verifier failure preserves only an installer error', async t => {
  const server = await localServer(t);
  const changed = new InstallError('The SSH host key has changed.');
  await assert.rejects(server.login(async () => { throw changed; }), error => error === changed);
  await assert.rejects(server.login(() => { throw new Error('private data'); }),
    error => error instanceof InstallError && error.message === 'SSH host key verification failed.');
  assert.deepEqual(server.attempts, []);
  assert.deepEqual(server.logs, []);
});

for (const reason of ['timeout', 'disconnect']) {
  test('a late approval after ' + reason + ' cannot resume login', { timeout: 5000 }, async t => {
    const server = await localServer(t);
    if (reason === 'timeout') t.mock.timers.enable({ apis: ['setTimeout'] });
    const answer = Promise.withResolvers();
    const asked = Promise.withResolvers();
    const pending = server.login((_key, signal) => {
      asked.resolve(signal);
      return answer.promise;
    });
    const signal = await asked.promise;
    assert.equal(signal.aborted, false);
    if (reason === 'timeout') t.mock.timers.tick(20000);
    else server.disconnect();
    await assert.rejects(pending, reason === 'timeout' ? /host key confirmation timed out/ : /SSH error|No connection/);
    assert.equal(signal.aborted, true);
    answer.resolve(true);
    await nextTurn();
    assert.deepEqual(server.attempts, []);
    assert.deepEqual(server.logs, []);
  });
}
