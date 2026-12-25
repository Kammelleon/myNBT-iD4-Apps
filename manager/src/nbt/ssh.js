// SPDX-License-Identifier: GPL-3.0-only
// authenticate the head unit before ssh2 can send the login
const { Client } = require('ssh2');
const { InstallError } = require('./errors');
const { execute } = require('./ssh-exec');

const DEFAULT_HOST = '169.254.199.99';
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

function connect(options, log, onDisconnect) {
  const { host = DEFAULT_HOST, port = 22, user = 'root', password, localAddress } = options;
  return new Promise((resolve, reject) => {
    const client = new Client();
    const lifetime = new AbortController();
    const lost = () => fail(new InstallError('SSH error: Connection lost before login.'));
    let ready = false;
    function fail(error) {
      if (lifetime.signal.aborted) return;
      lifetime.abort();
      if (!ready) reject(error);
      client.destroy();
    }
    client.on('error', error => fail(connectionError(error, host, port)));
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
      // the Manager reaches the head unit over a direct ENET cable, so it trusts its SSH key without checking it
      hostVerifier: () => true,
    });
  });
}

module.exports = { connect, DEFAULT_HOST };
