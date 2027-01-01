// SPDX-License-Identifier: GPL-3.0-only
// over a loopback SSH server: the Manager trusts the head unit's key and never leaks it or the password
const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');
const { once } = require('node:events');
const { test } = require('node:test');
const { Server, utils } = require('ssh2');
const { connect } = require('#nbt/ssh');

// ssh2 now and then writes a key that it cannot read back
function hostPair() {
  for (;;) {
    const pair = utils.generateKeyPairSync('ed25519');
    if (!(utils.parseKey(pair.private) instanceof Error)) return pair;
  }
}

async function localServer(t, { pair = hostPair(), accepts = true } = {}) {
  const host = '127.0.0.1';
  const attempts = [];
  const logs = [];
  const peers = new Set();
  const server = new Server({ hostKeys: [pair.private] }, peer => {
    peers.add(peer);
    peer.once('close', () => peers.delete(peer));
    peer.on('error', () => {});
    peer.on('authentication', request => {
      attempts.push(request.method);
      if (accepts) request.accept();
      else request.reject();
    });
  });
  server.listen(0, host);
  await once(server, 'listening');
  t.after(() => new Promise(resolve => {
    server.close(resolve);
    for (const peer of peers) peer.end();
  }));
  const address = { host, port: server.address().port, user: 'tester', password: 'local-test-only' };
  const key = createHash('sha256').update(utils.parseKey(pair.private).getPublicSSH()).digest('hex');
  return { attempts, key, logs, login: more => connect({ ...address, ...more }, text => logs.push(text)) };
}

test('any host key is accepted and password authentication starts at once', async t => {
  const server = await localServer(t);
  const session = await server.login();
  session.close();
  assert.deepEqual(server.attempts, ['password']);
  assert.doesNotMatch(server.logs.join(' '), /SHA256:|ssh-ed25519|local-test-only/);
});

test('a fresh, never-seen key connects just the same', async t => {
  const first = await localServer(t);
  (await first.login()).close();
  const second = await localServer(t);   // another host key entirely
  (await second.login()).close();
  assert.deepEqual(second.attempts, ['password']);
});

test('a refused password is tried once and reported as the failed login the window asks a password for', async t => {
  const server = await localServer(t, { accepts: false });
  await assert.rejects(server.login(), { message: 'Login failed: wrong user or password.' });
  assert.deepEqual(server.attempts, ['password']);
  assert.doesNotMatch(server.logs.join(' '), /local-test-only/);
});

test('an unreachable address is an installer error, with nothing sent', async t => {
  await assert.rejects(connect({ host: '127.0.0.1', port: 1, user: 'root', password: 'x' }, () => {}),
    /No connection to 127\.0\.0\.1:1/);
});

test('the caller can see which key the server showed', async t => {
  const server = await localServer(t);
  const shown = [];
  (await server.login({ onHostKey: key => shown.push(key) })).close();
  assert.deepEqual(shown, [server.key]);
});
