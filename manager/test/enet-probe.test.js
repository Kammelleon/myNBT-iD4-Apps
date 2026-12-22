// SPDX-License-Identifier: GPL-3.0-only
// SSH verification reads only the server banner: a valid line passes, a refused port and junk do not
const assert = require('node:assert/strict');
const { EventEmitter } = require('node:events');
const net = require('node:net');
const { test } = require('node:test');
const { tcpState, probeSsh } = require('#nbt/enet/probe');

function server(onConnection) {
  return new Promise(resolve => {
    const srv = net.createServer(socket => {
      socket.on('error', () => {});  // the probe closes mid-stream; a reset here is expected
      onConnection(socket);
    });
    srv.listen(0, '127.0.0.1', () => resolve({ srv, port: srv.address().port }));
  });
}

test('a real SSH banner is accepted', async t => {
  const { srv, port } = await server(socket => socket.write('SSH-2.0-OpenSSH_5.2\r\n'));
  t.after(() => srv.close());
  assert.equal(await probeSsh('127.0.0.1', { port }), 'SSH-2.0-OpenSSH_5.2');
  assert.equal(await tcpState('127.0.0.1', { port }), 'open');
});

function probeChunk(data) {
  const socket = new EventEmitter();
  socket.destroy = () => {};
  const result = probeSsh('127.0.0.1', { connect: () => socket });
  socket.emit('connect');
  socket.emit('data', data);
  return result;
}

test('a banner is accepted with a large protocol payload in the same chunk', async () => {
  const banner = 'SSH-2.0-dropbear';
  const chunk = Buffer.concat([Buffer.from(banner + '\r\n'), Buffer.alloc(8192)]);
  assert.equal(await probeChunk(chunk), banner);
});

test('the 255-byte SSH identification limit includes the line ending', async () => {
  const banner = 'SSH-2.0-'.padEnd(253, 'a');
  assert.equal(await probeChunk(Buffer.from(banner + '\r\n')), banner);
  await assert.rejects(probeChunk(Buffer.from(banner + 'a\r\n')), /Invalid SSH identification/);
});

test('a malformed SSH banner is rejected even though the port is open', async t => {
  const { srv, port } = await server(socket => socket.write('SSH-1.5-Legacy\r\n'));
  t.after(() => srv.close());
  await assert.rejects(probeSsh('127.0.0.1', { port }), /Invalid SSH identification/);
});

test('a pre-identification line is skipped before the banner', async t => {
  const { srv, port } = await server(socket => socket.write('hello from gateway\r\nSSH-2.0-dropbear\r\n'));
  t.after(() => srv.close());
  assert.equal(await probeSsh('127.0.0.1', { port }), 'SSH-2.0-dropbear');
});

test('a refused port reports refused, not open', async () => {
  // a port with no listener on loopback refuses immediately
  const { srv, port } = await server(() => {});
  await new Promise(done => srv.close(done));
  assert.equal(await tcpState('127.0.0.1', { port, timeout: 1000 }), 'refused');
  await assert.rejects(probeSsh('127.0.0.1', { port, timeout: 1000 }), /unavailable/);
});

test('a connection that closes before a banner is rejected, not left hanging', async t => {
  const { srv, port } = await server(socket => socket.end());  // accept, then close with no banner
  t.after(() => srv.close());
  await assert.rejects(probeSsh('127.0.0.1', { port, timeout: 2000 }), /closed before an SSH banner/);
});

test('a stalled identification is ended by the absolute deadline', async t => {
  // a connected peer that dribbles a partial line and never finishes it
  const { srv, port } = await server(socket => socket.write('SSH-2.0-partial'));
  t.after(() => srv.close());
  const started = Date.now();
  await assert.rejects(probeSsh('127.0.0.1', { port, timeout: 300 }), /identification timed out/);
  assert.ok(Date.now() - started < 1500, 'the deadline was enforced promptly');
});
