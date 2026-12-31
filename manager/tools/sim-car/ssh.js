// SPDX-License-Identifier: GPL-3.0-only
// the SSH server of the simulated car, limited to the algorithms of the head unit's dropbear
const { generateKeyPairSync } = require('node:crypto');
const { once } = require('node:events');
const net = require('node:net');
const { Server } = require('ssh2');

const algorithms = {
  kex: ['diffie-hellman-group14-sha1', 'diffie-hellman-group1-sha1'],
  serverHostKey: ['ssh-rsa'],
  cipher: ['aes128-ctr'],
  hmac: ['hmac-sha1'],
};

function hostKey() {
  return generateKeyPairSync('rsa', {
    modulusLength: 2048,
    publicKeyEncoding: { type: 'spki', format: 'pem' },
    privateKeyEncoding: { type: 'pkcs1', format: 'pem' },
  }).privateKey;
}

async function answer(stream, command, run) {
  const input = [];
  stream.on('error', () => {});
  stream.on('data', chunk => input.push(chunk));
  await once(stream, 'end');
  const { code, stdout, stderr } = await run(command, Buffer.concat(input));
  if (!stream.writable) return;
  if (stderr.length) stream.stderr.write(stderr);
  if (stdout.length) stream.write(stdout);
  stream.exit(code);
  stream.end();
}

function greet(peer, password, run) {
  peer.on('error', () => {});
  peer.on('authentication', request => {
    if (request.method === 'password' && request.username === 'root' && request.password === password) request.accept();
    else request.reject(['password']);
  });
  peer.on('session', accept => {
    accept().on('exec', (acceptExec, _reject, { command }) => {
      answer(acceptExec(), command, run).catch(() => peer.end());
    });
  });
}

// a port where nothing listens
async function freePort(host) {
  const server = net.createServer().listen(0, host);
  await once(server, 'listening');
  const { port } = server.address();
  await new Promise(done => server.close(done));
  return port;
}

// the port refuses connections until open() and again after shut()
async function createSsh({ host, port, password, run }) {
  const ssh = new Server({ hostKeys: [hostKey()], algorithms, ident: 'dropbear_2012.55' },
    peer => greet(peer, password, run));
  const sockets = new Set();
  const listener = net.createServer({ noDelay: true }, socket => {
    sockets.add(socket);
    socket.on('error', () => {});
    socket.once('close', () => sockets.delete(socket));
    ssh.injectSocket(socket);
  });
  const own = port || await freePort(host);
  const dropSessions = () => { for (const socket of sockets) socket.destroy(); };
  async function open() {
    if (listener.listening) return;
    listener.listen(own, host);
    await once(listener, 'listening');
  }
  async function shut() {
    if (!listener.listening) return;
    const closed = new Promise(done => listener.close(done));
    dropSessions();
    await closed;
  }
  return {
    port: own, open, shut, dropSessions, close: shut,
    sessions: () => sockets.size,
    freezeSessions: () => { for (const socket of sockets) socket.pause(); },
  };
}

module.exports = { createSsh };
