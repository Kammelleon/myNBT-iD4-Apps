// SPDX-License-Identifier: GPL-3.0-only
// head unit search: order of the candidates, ARP parsing, subnet scan, ports and cancelling
const assert = require('node:assert/strict');
const net = require('node:net');
const { test } = require('node:test');
const { discover, parseArp, probe, subnetHosts } = require('#nbt/discover');

function fakeProbe(answers) {
  const asked = [];
  const probeHost = async (host, port) => {
    asked.push(host + ':' + port);
    return answers[host + ':' + port] ?? null;
  };
  return { asked, probeHost };
}

test('the usual address is tried first, on both ports', async () => {
  const { asked, probeHost } = fakeProbe({ '169.254.199.99:31': 'SSH-2.0-OpenSSH' });
  const found = await discover({ probeHost, neighbours: async () => [], ownAddresses: () => ['169.254.1.2'] });
  assert.deepEqual(found, { host: '169.254.199.99', port: 31, banner: 'SSH-2.0-OpenSSH' });
  assert.deepEqual(asked, ['169.254.199.99:22', '169.254.199.99:31']);
});

test('ARP neighbours come before the subnet scan', async () => {
  const { asked, probeHost } = fakeProbe({ '169.254.40.7:22': 'SSH-2.0-x' });
  const found = await discover({ probeHost, neighbours: async () => ['169.254.40.7'], ownAddresses: () => ['169.254.1.2'] });
  assert.equal(found.host, '169.254.40.7');
  assert.ok(asked.length <= 4);
});

test('the subnet scan finds a unit elsewhere and skips the PC itself', async () => {
  const { asked, probeHost } = fakeProbe({ '169.254.3.20:22': 'SSH-2.0-x' });
  const progress = [];
  const found = await discover({ probeHost, neighbours: async () => [], ownAddresses: () => ['169.254.3.19'],
    onProgress: value => progress.push(value) });
  assert.deepEqual(found, { host: '169.254.3.20', port: 22, banner: 'SSH-2.0-x' });
  assert.ok(!asked.includes('169.254.3.19:22'));
  assert.ok(asked.indexOf('169.254.199.1:22') < asked.indexOf('169.254.1.1:22'));
  assert.ok(progress.length > 0 && progress.every(({ total }) => total === 254 * 254 - 2));
});

test('without a 169.254 address on the PC the subnet is not scanned', async () => {
  const { asked, probeHost } = fakeProbe({});
  const lines = [];
  assert.equal(await discover({ probeHost, neighbours: async () => [], ownAddresses: () => [], log: line => lines.push(line) }), null);
  assert.deepEqual(asked, ['169.254.199.99:22', '169.254.199.99:31']);
  assert.ok(lines.some(line => line.includes('no 169.254 address')));
});

test('cancelling stops the scan', async () => {
  const controller = new AbortController();
  let probes = 0;
  const probeHost = async () => {
    probes += 1;
    if (probes === 600) controller.abort();
    return null;
  };
  const found = await discover({ probeHost, signal: controller.signal, neighbours: async () => [], ownAddresses: () => ['169.254.1.2'] });
  assert.equal(found, null);
  assert.ok(probes < 2000);
});

test('ARP output from Windows', () => {
  const text = `Interface: 169.254.10.2 --- 0x7
  Internet Address      Physical Address      Type
  169.254.199.99        00-1a-2b-3c-4d-5e     dynamic
  169.254.255.255       ff-ff-ff-ff-ff-ff     static
  192.168.0.1           0c-0e-76-dc-f2-49     dynamic
  224.0.0.22            01-00-5e-00-00-16     static`;
  assert.deepEqual(parseArp(text), ['169.254.199.99']);
});

test('subnet order and range', () => {
  const hosts = [...subnetHosts(new Set())];
  assert.equal(hosts.length, 254 * 254);
  assert.equal(hosts[0], '169.254.199.1');
  assert.ok(!hosts.some(host => /^169\.254\.(0|255)\./.test(host) || /\.(0|255)$/.test(host)));
});

test('probe reads the SSH banner and rejects other servers', async t => {
  const servers = [];
  const listen = reply => new Promise(resolve => {
    const server = net.createServer(socket => socket.end(reply));
    servers.push(server);
    server.listen(0, '127.0.0.1', () => resolve(server.address().port));
  });
  t.after(() => servers.forEach(server => server.close()));
  assert.equal(await probe('127.0.0.1', await listen('SSH-2.0-OpenSSH_4.3\r\n')), 'SSH-2.0-OpenSSH_4.3');
  assert.equal(await probe('127.0.0.1', await listen('HTTP/1.0 400 Bad\r\n')), null);
});
