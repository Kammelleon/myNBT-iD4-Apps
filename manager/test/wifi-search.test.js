// SPDX-License-Identifier: GPL-3.0-only
// the search over Wi-Fi: which addresses it asks, in which order, and how it greets the server on port 8000
const assert = require('node:assert/strict');
const net = require('node:net');
const { test } = require('node:test');
const { probe } = require('#nbt/discover');
const { findOverWifi } = require('#nbt/wifi-search');

const wifi = (address, name = 'Wi-Fi') => ({ name, address, linkLocal: false, virtual: false });
const BANNER = 'SSH-2.0-dropbear';

function world(...answering) {
  const asked = [];
  const probeHost = async (host, port, _signal, from) => {
    asked.push(`${host}:${port}`);
    return answering.includes(`${host}:${port}`) ? BANNER + ' ' + from : null;
  };
  return { asked, probeHost };
}

test('on the car\'s own network its usual address is asked first and alone', async () => {
  const { asked, probeHost } = world('192.168.105.1:8000');
  const found = await findOverWifi({ probeHost, adapters: [wifi('192.168.105.20')] });
  assert.deepEqual([found.host, found.port, found.localAddress], ['192.168.105.1', 8000, '192.168.105.20']);
  assert.deepEqual(asked, ['192.168.105.1:8000']);
});

test('an adapter with its own network: the last address, then every other one', async () => {
  const last = { host: '192.168.16.149', port: 8000 };
  const known = world('192.168.16.149:8000');
  await findOverWifi({ ...known, last, adapters: [wifi('192.168.16.183')] });
  assert.deepEqual(known.asked, ['192.168.16.149:8000']);
  const moved = world('192.168.16.7:8000');
  const found = await findOverWifi({ ...moved, last, adapters: [wifi('192.168.16.183')] });
  assert.equal(found.host, '192.168.16.7');
  assert.ok(!moved.asked.includes('192.168.16.183:8000'));
});

test('nothing outside the network of an adapter is asked', async () => {
  const { asked, probeHost } = world();
  const last = { host: '8.8.8.8', port: 22 };
  assert.equal(await findOverWifi({ probeHost, last, adapters: [wifi('192.168.1.5')] }), null);
  assert.equal(asked.length, 253);
  assert.ok(asked.every(target => /^192\.168\.1\.\d+:8000$/.test(target)));
});

test('public, ENET, virtual and container addresses are left alone', async () => {
  const { asked, probeHost } = world();
  const adapters = [wifi('80.1.2.3'), wifi('169.254.10.20'), { ...wifi('192.168.56.1'), virtual: true },
    wifi('172.17.0.1', 'docker0')];
  assert.equal(await findOverWifi({ probeHost, adapters }), undefined);
  assert.deepEqual(asked, []);
});

test('the likely addresses of every adapter come before a whole network, and a choice limits it to one', async () => {
  const adapters = [wifi('192.168.1.5'), wifi('192.168.105.20')];
  const { asked, probeHost } = world('192.168.105.1:8000');
  await findOverWifi({ probeHost, adapters });
  assert.deepEqual(asked, ['192.168.105.1:8000']);
  const one = world('192.168.105.1:8000');
  assert.equal(await findOverWifi({ ...one, adapters, localAddress: '192.168.1.5' }), null);
});

test('a stopped search ends', async () => {
  const stop = new AbortController();
  let asked = 0;
  const probeHost = async () => { if (++asked === 70) stop.abort(); return null; };
  assert.equal(await findOverWifi({ probeHost, signal: stop.signal, adapters: [wifi('192.168.1.5')] }), null);
  assert.ok(asked < 200);
});

test('a server that waits for the client answers to the greeting', async t => {
  const server = net.createServer(socket => socket.once('data', text =>
    socket.end(text.toString().startsWith('SSH-') ? BANNER + '\r\n' : 'HTTP/1.1 400\r\n')));
  await new Promise(done => server.listen(0, '127.0.0.1', done));
  t.after(() => server.close());
  assert.equal(await probe('127.0.0.1', server.address().port, undefined, undefined, { hello: 'SSH-2.0-x\r\n' }), BANNER);
});
