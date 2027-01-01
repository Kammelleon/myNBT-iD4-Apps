// SPDX-License-Identifier: GPL-3.0-only
// authenticate the head unit before ssh2 can send the login
const { createHash } = require('node:crypto');
const { Client } = require('ssh2');
const { InstallError } = require('./errors');
const { execute } = require('./ssh-exec');

const DEFAULT_HOST = '169.254.199.99';
// a unit that is there answers at once, but its old SSH server can take long over the login
const ANSWER_MS = 20000, LOGIN_MS = 90000;
const algorithms = {
  serverHostKey: { append: ['ssh-rsa'] },
  kex: { append: ['diffie-hellman-group14-sha1', 'diffie-hellman-group1-sha1', 'diffie-hellman-group-exchange-sha1'] },
  cipher: { append: ['aes128-cbc', 'aes256-cbc', '3des-cbc'] },
  hmac: { append: ['hmac-sha1'] },
};

function connectionError(error, host, port) {
  if (error.level === 'client-authentication') return new InstallError('Login failed: wrong user or password.');
  if (error.level === 'client-socket' || error.level === 'client-timeout' || error.code) {
    return new InstallError('No connection to ' + host + ':' + port + ' (' + error.message +
      '). Cable, IP address and ignition?');
  }
  return new InstallError('SSH error: ' + error.message);
}

function connect(options, log, onDisconnect, { answerMs = ANSWER_MS, loginMs = LOGIN_MS } = {}) {
  const { host = DEFAULT_HOST, port = 22, user = 'root', password, localAddress, onHostKey } = options;
  return new Promise((resolve, reject) => {
    const client = new Client();
    const lifetime = new AbortController();
    const lost = () => fail(new InstallError('SSH error: Connection lost before login.'));
    let ready = false, reached = '';
    const seconds = ms => Math.round(ms / 1000) + ' s';
    // nobody there after the first wait; a unit that did answer has the second one for the rest
    let patience = setTimeout(() => fail(new InstallError('No connection to ' + host + ':' + port +
      ' (no answer within ' + seconds(answerMs) + '). Cable, IP address and ignition?')), answerMs);
    function fail(error) {
      if (lifetime.signal.aborted) return;
      clearTimeout(patience);
      lifetime.abort();
      if (!ready) reject(error);
      client.destroy();
    }
    client.on('error', error => fail(error.level === 'client-timeout' && reached ?
      new InstallError('SSH login not finished after ' + seconds(loginMs) + ' (last step: ' + reached + ').') :
      connectionError(error, host, port)));
    client.once('connect', () => {
      clearTimeout(patience);
      reached = 'connected';
      patience = setTimeout(() => log('The head unit is slow to answer the login. Waiting up to ' + seconds(loginMs) + '.'),
        answerMs);
    });
    client.once('handshake', () => { reached = 'keys exchanged'; });
    client.once('end', lost);
    client.once('close', () => {
      lost();
      if (ready) onDisconnect?.();
    });
    client.once('ready', () => {
      clearTimeout(patience);
      if (lifetime.signal.aborted) return client.destroy();
      ready = true;
      log('SSH ' + user + '@' + host + ':' + port + (localAddress ? ' from ' + localAddress : ''));
      // the PC's address on the link this session uses, so a reset through the gateway stays on it
      const linkAddress = client._sock?.localAddress?.replace(/^::ffff:/, '');
      resolve({ execute: (command, opts) => execute(client, command, opts), close: () => client.end(), linkAddress });
    });
    client.connect({
      host, port, username: user, password, ...(localAddress ? { localAddress } : {}),
      authHandler: ['password'], readyTimeout: loginMs, keepaliveInterval: 15000, algorithms,
      // the Manager reaches the head unit over a direct ENET cable, so it trusts its SSH key without checking it
      hostVerifier: key => {
        onHostKey?.(createHash('sha256').update(key).digest('hex'));
        return true;
      },
    });
  });
}

module.exports = { connect, DEFAULT_HOST };
