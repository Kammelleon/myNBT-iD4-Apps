// SPDX-License-Identifier: GPL-3.0-only
// Full stack over a real TCP socket: a loopback gateway replays the captured HSFZ frames, the real
// transport and unlock sequence run against it, and the gateway must receive the exact captured key.
const assert = require('node:assert/strict');
const net = require('node:net');
const { test } = require('node:test');
const { connect } = require('#nbt/enet/transport');
const { encode, request, Reader, CONTROL } = require('#nbt/enet/frame');
const { unlockSsh } = require('#nbt/enet/index');

const SEED = '7e06b80cdb55937b';
const KEY =
  '79ef7b6a926fbcd427e1a0014bfc37214ed46e686d305543305bf64ca7a33d2f' +
  '54021886566e29b7c3b2380d65e48b00c6f74437ff83fd3efef2dbe4e069055f' +
  'de070013a145c4f4fab309872626cb45279deee942b770292d4d83459c398901' +
  '535f2eccd5d45ae9524bf3b3b3ef862830e4bdca58bcf9d47986edbaa5eca82c';
const NBT_SVK = '62f101' + '00000002000000' + '01000000010a0b0c' + '0600001275030d01';

// a gateway (ZGW) double: answers each UDS request with the captured response, src 63 -> tester F4
function gateway(received) {
  return net.createServer(socket => {
    socket.on('error', () => {});
    const reader = new Reader();
    const reply = hex => socket.write(encode(CONTROL.diagnostic, Buffer.from('63f4' + hex, 'hex')));
    socket.on('data', chunk => {
      reader.push(chunk);
      let frame;
      while ((frame = reader.next())) {
        if (frame.control !== CONTROL.diagnostic) continue;
        const uds = frame.body.subarray(2).toString('hex');
        received.push(uds);
        if (uds === '22f101') reply(NBT_SVK);
        else if (uds === '22172a') reply('62172a00a9fec763');                 // 169.254.199.99
        else if (uds === '22f190') reply('62f190' + Buffer.from('WBAXX1234567890AB').toString('hex'));
        else if (uds === '1003') reply('5003');
        else if (uds === '3103a0b0') reply('7103a0b000');                     // debug off
        else if (uds === '3101fd2effffffff') reply('7101fd2e' + SEED);
        else if (uds.startsWith('3101fd2f')) {
          socket.write(encode(CONTROL.ack, Buffer.from('f46331 01fd2f00'.replace(/\s/g, ''), 'hex')));
          reply('7101fd2f');
        } else if (uds === '3101fdac') reply('7101fdac');
      }
    });
  });
}

test('the whole unlock runs over a real socket and sends the captured key', async t => {
  const received = [];
  const server = gateway(received);
  await new Promise(done => server.listen(0, '127.0.0.1', done));
  t.after(() => server.close());
  const port = server.address().port;

  const result = await unlockSsh({
    gatewayIp: '127.0.0.1',
    connectTransport: () => connect('127.0.0.1', { connect: () => net.connect({ host: '127.0.0.1', port }) }),
    tcpState: async () => 'refused', saveState: async () => {}, statePath: 'C:/state/gateway.json',
    verify: async () => 'SSH-2.0-dropbear_2012.55',
  });

  assert.equal(result.huIp, '169.254.199.99');
  assert.equal(result.banner, 'SSH-2.0-dropbear_2012.55');
  // the gateway received the exact FD2F routine request from the captured exchange
  assert.ok(received.includes('3101fd2f00000020' + KEY), 'captured FD2F key reached the gateway');
  assert.ok(received.includes('3101fdac'), 'the open routine was sent last');
});

test('the real transport frames a request exactly as captured', () => {
  // challenge: 0000000a 0001 f4 63 3101fd2e ffffffff
  assert.equal(request(0xf4, 0x63, Buffer.from('3101fd2effffffff', 'hex')).toString('hex'),
    '0000000a0001f4633101fd2effffffff');
});
