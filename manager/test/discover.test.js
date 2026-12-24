// SPDX-License-Identifier: GPL-3.0-only
// head unit search: order of the candidates, ARP parsing, subnet scan, ports and cancelling
const assert = require('node:assert/strict');
const net = require('node:net');
const { test } = require('node:test');
const { interfaceOf, parseArpMac } = require('#nbt/arp');
const { discover, listAdapters, parseArp, probe, subnetHosts } = require('#nbt/discover');

function fakeProbe(answers) {
  const asked = [];
  const from = [];
  const probeHost = async (host, port, _signal, localAddress) => {
    asked.push(host + ':' + port);
    from.push(localAddress);
    return answers[host + ':' + port] ?? null;
  };
  return { asked, from, probeHost };
}

test('the usual address is tried first, on both ports', async () => {
  const { asked, probeHost } = fakeProbe({ '169.254.199.99:31': 'SSH-2.0-OpenSSH' });
  const found = await discover({ probeHost, neighbours: async () => [], ownAddresses: () => ['169.254.1.2'] });
  assert.deepEqual(found, { host: '169.254.199.99', port: 31, banner: 'SSH-2.0-OpenSSH', localAddress: '169.254.1.2' });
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
  assert.deepEqual(found, { host: '169.254.3.20', port: 22, banner: 'SSH-2.0-x', localAddress: '169.254.3.19' });
  assert.ok(!asked.includes('169.254.3.19:22'));
  assert.ok(asked.indexOf('169.254.199.1:22') < asked.indexOf('169.254.1.1:22'));
  assert.ok(progress.length > 0 && progress.every(({ total }) => total === 254 * 254));
});

test('without a 169.254 address on the PC nothing is probed', async () => {
  const { asked, probeHost } = fakeProbe({});
  await assert.rejects(discover({ probeHost, neighbours: async () => [], ownAddresses: () => [] }), /^Error: No ENET link/);
  assert.deepEqual(asked, []);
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

test('every probe leaves through the chosen adapter', async () => {
  const { from, probeHost } = fakeProbe({ '169.254.7.7:22': 'SSH-2.0-x' });
  const found = await discover({ probeHost, localAddress: '169.254.9.9', neighbours: async () => [],
    ownAddresses: () => ['169.254.1.2', '169.254.9.9'] });
  assert.equal(found.localAddress, '169.254.9.9');
  assert.ok(from.every(address => address === '169.254.9.9'));
});

test('automatic mode tries each ENET adapter in turn', async () => {
  const { from, probeHost } = fakeProbe({ '169.254.199.99:22@169.254.9.9': 'never' });
  const seen = new Set();
  const found = await discover({
    probeHost: async (host, port, signal, localAddress) => {
      seen.add(localAddress);
      return host === '169.254.199.99' && localAddress === '169.254.9.9' ? 'SSH-2.0-x' : null;
    },
    neighbours: async () => [], ownAddresses: () => ['169.254.1.2', '169.254.9.9'],
  });
  assert.equal(found.localAddress, '169.254.9.9');
  assert.deepEqual([...seen], ['169.254.1.2', '169.254.9.9']);
  assert.equal(from.length, 0);
});

test('an adapter without a 169.254 address is refused', async () => {
  await assert.rejects(discover({ localAddress: '192.168.0.5', ownAddresses: () => [] }), /^Error: No ENET link: the adapter/);
});

test('adapters: ENET first, virtual last, loopback and IPv6 left out', () => {
  const list = listAdapters({
    'vEthernet (WSL)': [{ family: 'IPv4', address: '172.30.0.1', internal: false }],
    Ethernet: [{ family: 'IPv4', address: '192.168.0.10', internal: false }, { family: 'IPv6', address: 'fe80::1', internal: false }],
    'Ethernet 2': [{ family: 'IPv4', address: '169.254.10.2', internal: false }],
    'Loopback Pseudo-Interface 1': [{ family: 'IPv4', address: '127.0.0.1', internal: true }],
  });
  assert.deepEqual(list.map(({ name }) => name), ['Ethernet 2', 'Ethernet', 'vEthernet (WSL)']);
  assert.deepEqual(list.map(({ linkLocal }) => linkLocal), [true, false, false]);
});

test('ARP output from Windows', () => {
  const text = `Interface: 169.254.10.2 --- 0x7
  Internet Address      Physical Address      Type
  169.254.199.99        00-1a-2b-3c-4d-5e     dynamic
  169.254.255.255       ff-ff-ff-ff-ff-ff     static
  192.168.0.1           0c-0e-76-dc-f2-49     dynamic
  224.0.0.22            01-00-5e-00-00-16     static`;
  assert.deepEqual(parseArp(text), ['169.254.199.99']);
  assert.deepEqual(parseArp(text, '169.254.10.2'), ['169.254.199.99']);
  assert.deepEqual(parseArp(text, '169.254.99.1'), []);
});

test('adapters on macOS: tunnels, bridges and AirDrop links last', () => {
  const list = listAdapters({
    utun3: [{ family: 'IPv4', address: '100.64.0.2', internal: false }],
    bridge100: [{ family: 'IPv4', address: '192.168.64.1', internal: false }],
    en0: [{ family: 'IPv4', address: '192.168.0.10', internal: false }],
    en7: [{ family: 'IPv4', address: '169.254.10.2', internal: false }],
    lo0: [{ family: 'IPv4', address: '127.0.0.1', internal: true }],
  });
  assert.deepEqual(list.map(({ name }) => name), ['en7', 'en0', 'bridge100', 'utun3']);
  assert.deepEqual(list.map(({ virtual }) => virtual), [false, false, true, true]);
});

test('ARP output from macOS', () => {
  const text = `? (169.254.199.99) at 0:1a:2b:3c:4d:5e on en7 [ethernet]
? (169.254.255.255) at ff:ff:ff:ff:ff:ff on en7 [ethernet]
? (169.254.40.7) at (incomplete) on en7 [ethernet]
? (169.254.77.1) at 8:0:27:aa:bb:cc on en0 ifscope [ethernet]
? (192.168.0.1) at c:e:76:dc:f2:49 on en0 ifscope [ethernet]
? (224.0.0.251) at 1:0:5e:0:0:fb on en0 ifscope permanent [ethernet]`;
  assert.deepEqual(parseArpMac(text), ['169.254.199.99', '169.254.77.1']);
  assert.deepEqual(parseArpMac(text, 'en7'), ['169.254.199.99']);
  assert.deepEqual(parseArpMac(text, 'en5'), []);
});

test('the interface an adapter address belongs to', () => {
  const interfaces = { en0: [{ address: '192.168.0.10' }], en7: [{ address: 'fe80::1' }, { address: '169.254.10.2' }] };
  assert.equal(interfaceOf('169.254.10.2', interfaces), 'en7');
  assert.equal(interfaceOf('169.254.99.1', interfaces), undefined);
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
