// SPDX-License-Identifier: GPL-3.0-only
// authenticate the head unit before ssh2 can send the login
const { createHash } = require('node:crypto');
const { Client, utils } = require('ssh2');
const { InstallError } = require('./errors');
const { execute } = require('./ssh-exec');

const DEFAULT_HOST = '169.254.199.99';
const algorithms = {
  serverHostKey: { append: ['ssh-rsa'] },
  kex: { append: ['diffie-hellman-group14-sha1', 'diffie-hellman-group1-sha1', 'diffie-hellman-group-exchange-sha1'] },
  cipher: { append: ['aes128-cbc', 'aes256-cbc', '3des-cbc'] },
  hmac: { append: ['hmac-sha1'] },
};

function fingerprintOf(key) {
  return 'SHA256:' + createHash('sha256').update(key).digest('base64').replace(/=+$/, '');
}

function connectionError(error, host, port, confirming) {
  if (error.level === 'client-authentication') return new InstallError('Login failed: wrong user or password.');
  if (confirming && error.level === 'client-timeout') {
    return new InstallError('SSH host key confirmation timed out. Connect again.');
  }
  if (error.level === 'client-socket' || error.level === 'client-timeout' || error.code) {
    return new InstallError('No connection to ' + host + ':' + port + ' (' + error.message +
      '). Cable, IP address and ignition?');
  }
  return new InstallError('SSH error: ' + error.message);
}

function verification(verifyHostKey, signal, fail) {
  let confirming = false;
  async function check(key) {
    const { type } = utils.parseKey(key);
    if (!type) throw new InstallError('Invalid SSH host key.');
    const trusted = await verifyHostKey({ fingerprint: fingerprintOf(key), type }, signal);
    if (trusted !== true) throw new InstallError('SSH host key was not accepted.');
  }
  // ssh2 treats any return value, including a Promise, as the immediate answer
  function hostVerifier(key, done) {
    if (signal.aborted) return;
    confirming = true;
    check(key).then(() => {
      confirming = false;
      if (!signal.aborted) done(true);
    }, error => {
      if (signal.aborted) return;
      fail(error instanceof InstallError ? error : new InstallError('SSH host key verification failed.'));
      done(false);
    }).catch(() => fail(new InstallError('SSH handshake failed.')));
  }
  return { hostVerifier, get confirming() { return confirming; } };
}

function connect(options, log, onDisconnect) {
  const { host = DEFAULT_HOST, port = 22, user = 'root', password, localAddress, verifyHostKey } = options;
  return new Promise((resolve, reject) => {
    if (typeof verifyHostKey !== 'function') throw new InstallError('SSH host key verification is required.');
    const client = new Client();
    const lifetime = new AbortController();
    const lost = () => fail(new InstallError('SSH error: Connection lost before login.'));
    const verificationState = verification(verifyHostKey, lifetime.signal, fail);
    let ready = false;
    function fail(error) {
      if (lifetime.signal.aborted) return;
      lifetime.abort();
      if (!ready) reject(error);
      client.destroy();
    }
    client.on('error', error => {
      fail(connectionError(error, host, port, verificationState.confirming));
    });
    client.once('end', lost);
    client.once('close', () => {
      lost();
      if (ready) onDisconnect?.();
    });
    client.once('ready', () => {
      if (lifetime.signal.aborted) return client.destroy();
      ready = true;
      log('SSH ' + user + '@' + host + ':' + port + (localAddress ? ' from ' + localAddress : ''));
      // the PC's address on the link this session uses, so a reset through the gateway stays on it
      const linkAddress = client._sock?.localAddress?.replace(/^::ffff:/, '');
      resolve({ execute: (command, opts) => execute(client, command, opts), close: () => client.end(), linkAddress });
    });
    client.connect({
      host, port, username: user, password, ...(localAddress ? { localAddress } : {}),
      authHandler: ['password'], readyTimeout: 20000, keepaliveInterval: 15000, algorithms,
      hostVerifier: verificationState.hostVerifier,
    });
  });
}

module.exports = { connect, DEFAULT_HOST, fingerprintOf };
