// SPDX-License-Identifier: GPL-3.0-only
const assert = require('node:assert/strict');
const { test } = require('node:test');
const net = require('node:net');
const { restartHeadUnit, resetThroughGateway, RESET_COMMAND } = require('#nbt/restart');

function session(answer) {
  const sent = [];
  return { sent, execute: async command => { sent.push(command); return answer(); } };
}

test('restart runs nbt_reset on the head unit and nothing else', async () => {
  const head = session(() => ({ code: 0, stdout: Buffer.alloc(0), stderr: Buffer.alloc(0) }));
  await restartHeadUnit(head, undefined, () => {});
  assert.deepEqual(head.sent, [RESET_COMMAND]);
  assert.match(RESET_COMMAND, /nbt_reset$/);
  assert.doesNotMatch(RESET_COMMAND, /shutdown/);
});

test('a dropped connection while nbt_reset runs is reported as not confirmed', async () => {
  const head = session(() => { throw Object.assign(new Error('SSH error: Connection lost.'), { started: true }); });
  await assert.rejects(restartHeadUnit(head, undefined, () => {}), /Restart not confirmed/);
});

test('a connection that drops before the command started is not reported as a restart', async () => {
  const head = session(() => { throw Object.assign(new Error('SSH error: Connection lost.'), { started: false }); });
  await assert.rejects(restartHeadUnit(head, undefined, () => {}), /dropped before the head unit took/);
  assert.equal(head.sent.length, 1);
});

test('without nbt_reset and without a known link nothing is sent through a gateway', async () => {
  const head = session(() => ({ code: 127, stdout: Buffer.alloc(0), stderr: Buffer.alloc(0) }));
  await assert.rejects(restartHeadUnit(head, undefined, () => {}), /which network adapter/);
});

test('a refused reset is reported', async () => {
  const head = session(() => ({ code: 2, stdout: Buffer.from('refused'), stderr: Buffer.alloc(0) }));
  await assert.rejects(restartHeadUnit(head, undefined, () => {}), /nbt_reset failed \(2\): refused/);
});

test('a gateway that keeps answering "pending" is given up at the fixed limit', async t => {
  // 7F 11 78 every 50 ms renews the answer wait each time
  const pending = Buffer.from([0, 0, 0, 5, 0, 1, 0x63, 0xF4, 0x7F, 0x11, 0x78]);
  const server = net.createServer(socket => {
    const timer = setInterval(() => socket.write(pending), 50);
    socket.on('close', () => clearInterval(timer));
    socket.on('error', () => {});
  });
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  t.after(() => server.close());
  const { port } = server.address();
  const started = Date.now();
  const connect = net.connect;
  net.connect = options => connect({ ...options, port });
  t.after(() => { net.connect = connect; });
  await assert.rejects(resetThroughGateway('127.0.0.1', '127.0.0.1', () => {}, 200, 600), /within 0.6 seconds/);
  assert.ok(Date.now() - started < 2000);
});

test('the search for gateways can be supplied', async () => {
  const lines = [];
  const remote = { linkAddress: '169.254.1.2', execute: async () => ({ code: 127 }) };
  const asked = [];
  const restart = found => restartHeadUnit(remote, undefined, line => lines.push(line),
    { findGateways: async link => { asked.push(link); return found; } });
  await assert.rejects(restart(['169.254.1.1', '169.254.2.1']), /More than one car/);
  await assert.rejects(restart([]), /Could not find the car's gateway/);
  assert.deepEqual(asked, ['169.254.1.2', '169.254.1.2']);
});
