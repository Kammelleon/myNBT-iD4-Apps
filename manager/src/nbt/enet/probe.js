// SPDX-License-Identifier: GPL-3.0-only
// Verify the real SSH service: a positive UDS reply is not an open port 22. No password, no commands.
const net = require('node:net');
const { InstallError } = require('../errors');

const BANNER = /^SSH-(?:2\.0|1\.99)-[\x21-\x7e]+(?: [\x20-\x7e]*)?$/;

function source(localAddress) {
  return localAddress ? { localAddress } : {};
}

// a late ECONNRESET must not become an uncaught exception after we already have our answer
function closeQuietly(socket) {
  socket.on('error', () => {});
  socket.destroy();
}

// 'open' | 'refused' | 'unknown' — only an explicit refusal proves there is no listener
function tcpState(host, { port = 22, localAddress, timeout = 3000, connect = net.connect } = {}) {
  return new Promise(resolve => {
    const socket = connect({ host, port, ...source(localAddress) });
    let settled = false;
    const done = state => { if (settled) return; settled = true; clearTimeout(timer); closeQuietly(socket); resolve(state); };
    const timer = setTimeout(() => done('unknown'), timeout);  // an absolute bound on the connect attempt
    socket.on('connect', () => done('open'));
    socket.on('error', error => done(error.code === 'ECONNREFUSED' ? 'refused' : 'unknown'));
  });
}

// read the server identification line only; reject anything that is not a valid SSH banner
function probeSsh(host, { port = 22, localAddress, timeout = 3000, connect = net.connect } = {}) {
  return new Promise((resolve, reject) => {
    const socket = connect({ host, port, ...source(localAddress) });
    let data = Buffer.alloc(0);
    let settled = false;
    let connected = false;
    const settle = act => { if (settled) return; settled = true; clearTimeout(timer); closeQuietly(socket); act(); };
    const fail = message => settle(() => reject(new InstallError(message)));
    // one absolute deadline covers a stalled read, a slow dribble of bytes and a silent close alike
    const timer = setTimeout(() => fail(connected
      ? 'SSH identification timed out at ' + host + ':' + port + '.'
      : 'No TCP connection to ' + host + ':' + port + ' within the deadline.'), timeout);
    socket.on('connect', () => { connected = true; });
    socket.on('error', error => fail('SSH ' + host + ':' + port + ' unavailable (' + error.message + ').'));
    socket.on('close', () => fail('The connection to ' + host + ':' + port + ' closed before an SSH banner.'));
    socket.on('data', chunk => {
      data = Buffer.concat([data, chunk]);
      // one chunk may carry several lines; the SSH banner may follow pre-identification lines, and may be
      // followed by more protocol bytes in the same chunk, so extract whole lines before judging the size
      for (;;) {
        const end = data.indexOf(0x0a);
        if (end === -1) return data.length > 8192 ? fail('Oversized SSH identification from ' + host + '.') : undefined;
        if (end > 254) return fail('Invalid SSH identification from ' + host + '.');  // RFC 4253: line <= 255 with CRLF
        const line = data.subarray(0, end).toString('latin1').replace(/\r$/, '');
        data = data.subarray(end + 1);
        if (!line.startsWith('SSH-')) continue;  // a pre-identification line
        if (!BANNER.test(line)) return fail('Invalid SSH identification from ' + host + '.');
        return settle(() => resolve(line));
      }
    });
  });
}

async function waitForSsh(host, { wait = 30000, timeout = 3000, localAddress, port = 22, connect } = {}) {
  const deadline = Date.now() + wait;
  let last = 'no attempt';
  for (;;) {
    try {
      return await probeSsh(host, { port, localAddress, connect,
        timeout: Math.min(timeout, Math.max(50, deadline - Date.now())) });
    } catch (error) {
      last = error.message;
    }
    if (Date.now() >= deadline) throw new InstallError('SSH did not come up: ' + last);
    await new Promise(done => setTimeout(done, 500));
  }
}

module.exports = { tcpState, probeSsh, waitForSsh };
