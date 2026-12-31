// SPDX-License-Identifier: GPL-3.0-only
// the gateway of the simulated car: identification on UDP 6811, diagnostics of the head unit on TCP 6801
const dgram = require('node:dgram');
const { once } = require('node:events');
const net = require('node:net');
const { encode, Reader, CONTROL, HEADER } = require('#nbt/enet/frame');
const { HU } = require('#nbt/enet/unlock');
const { VIN } = require('./state');

const MAC = '001A37AABBCC';
const SECOND_HOST = '127.0.0.2';

async function udp(port, host) {
  const socket = dgram.createSocket('udp4');
  socket.bind(port, host);
  await once(socket, 'listening');
  return socket;
}

async function startIdentification({ host, port, diagadr, faults }) {
  const socket = await udp(port, host);
  const second = faults.get('second-gateway') ? await udp(0, SECOND_HOST) : null;
  const text = 'DIAGADR' + diagadr + 'BMWMAC' + MAC + 'BMWVIN' + VIN;
  const reply = encode(CONTROL.identification, Buffer.from(text, 'latin1'));
  socket.on('message', (message, from) => {
    if (faults.get('silent')) return;
    if (message.length !== HEADER || message.readUInt16BE(4) !== CONTROL.identification) return;
    for (const gateway of [socket, second]) gateway?.send(reply, from.port, from.address, () => {});
  });
  const close = () => Promise.all([socket, second].map(gateway => gateway && new Promise(done => gateway.close(done))));
  return { port: socket.address().port, close };
}

function serve(socket, reply, record) {
  const reader = new Reader();
  const answer = ({ control, body }) => {
    if (control !== CONTROL.diagnostic || body.length < 3 || body[1] !== HU) return;
    const [tester] = body;
    const uds = body.subarray(2).toString('hex');
    record(uds);
    const data = reply(uds);
    if (data === null) return;
    socket.write(encode(CONTROL.ack, body));
    socket.write(encode(CONTROL.diagnostic, Buffer.concat([Buffer.from([HU, tester]), Buffer.from(data, 'hex')])));
  };
  socket.on('error', () => {});
  socket.on('data', chunk => {
    try {
      reader.push(chunk);
      for (let frame = reader.next(); frame; frame = reader.next()) answer(frame);
    } catch {
      socket.destroy();
    }
  });
}

// reply gives the answer to a request in hex, or null for none
async function startDiagnostics({ host, port, reply, record }) {
  const sockets = new Set();
  const server = net.createServer(socket => {
    sockets.add(socket);
    socket.once('close', () => sockets.delete(socket));
    serve(socket, reply, record);
  });
  server.listen(port, host);
  await once(server, 'listening');
  const close = () => new Promise(done => {
    server.close(done);
    for (const socket of sockets) socket.destroy();
  });
  return { port: server.address().port, close };
}

module.exports = { startIdentification, startDiagnostics };
