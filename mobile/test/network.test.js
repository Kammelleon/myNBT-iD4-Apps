// SPDX-License-Identifier: GPL-3.0-only
// which addresses the phone asks for the gateway, and what it makes of the answers
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { createNetwork } = require('../node/network');
const { CABLE, entry, network, nobody } = require('./fake-network');

test('the 169.254 adapter is searched, never the Wi-Fi or mobile data', async () => {
  const phone = network({ answers: { gateway: '169.254.7.118' } });
  assert.deepEqual(await phone.discover(), { ip: '169.254.7.118', localAddress: '169.254.10.20' });
  const [{ localAddress, hosts }] = phone.asked;
  assert.equal(localAddress, '169.254.10.20');
  assert.equal(hosts.includes('169.254.10.20'), false);
  assert.equal(hosts.length, 254 * 254 - 1);
});

test('the page lists Wi-Fi and cable, the ENET link first', () => {
  assert.deepEqual(network().adapters().map(({ name, address, linkLocal }) => [name, address, linkLocal]),
    [['Cable (en5)', '169.254.10.20', true], ['Wi-Fi', '192.168.1.20', false]]);
});

test('without a 169.254 address only the addresses around the phone are asked', async () => {
  const phone = network({ interfaces: { en0: entry('192.168.4.2'), pdp_ip0: entry('10.40.1.2') } });
  await phone.discover();
  assert.equal(phone.asked[0].hosts.length, 253);
  assert.ok(phone.asked[0].hosts.every(host => host.startsWith('192.168.4.')));
});

test('a small search that found nothing is repeated once, because a packet is easily lost', async () => {
  const interfaces = { en0: entry('192.168.4.2') };
  const lost = [{}, { gateway: '192.168.4.9' }];
  const phone = network({ interfaces, answers: () => lost.shift() });
  assert.equal((await phone.discover()).ip, '192.168.4.9');
  const silent = network({ interfaces });
  assert.equal((await silent.discover()).ip, null);
  assert.equal(silent.asked.length, 2);
});

test('only the long search says that it runs, and always that it ended', async () => {
  const said = [];
  const onSearch = on => said.push(on);
  await network({ onSearch, interfaces: { en0: entry('192.168.4.2') } }).discover();
  assert.deepEqual(said, []);
  await assert.rejects(network({ onSearch, answers: () => { throw new Error('gone'); } }).discover(), /gone/);
  assert.deepEqual(said, [true, false]);
});

test('two 169.254 adapters have to be chosen from', async () => {
  const phone = network({ interfaces: { ...CABLE, en2: entry('169.254.99.1') } });
  await assert.rejects(phone.discover(), /Choose the network adapter connected to the head unit\./);
  assert.deepEqual(phone.asked, []);
  await phone.discover({ localAddress: '169.254.99.1' });
  assert.equal(phone.asked[0].localAddress, '169.254.99.1');
});

test('no network and an adapter that is gone are errors', async () => {
  const mobile = { pdp_ip0: entry('10.40.1.2') };
  await assert.rejects(network({ interfaces: mobile }).discover(), /No usable network adapter/);
  await assert.rejects(network().discover({ localAddress: '169.254.1.1' }), /No usable network adapter/);
});

test('two gateways are reported and none is remembered', async () => {
  const phone = network({ answers: { ambiguous: ['169.254.1.1', '169.254.2.2'] } });
  const result = await phone.discover();
  assert.equal(result.ip, null);
  assert.deepEqual(result.ambiguous, ['169.254.1.1', '169.254.2.2']);
  assert.deepEqual(await phone.findGateways('169.254.10.20'), ['169.254.1.1', '169.254.2.2']);
  assert.deepEqual(phone.alone, []);
});

test('nothing answered: it tells whether a request left at all', async () => {
  assert.deepEqual(await network().discover(), { ip: null, reached: true, errors: [] });
  const blocked = network({ answers: { sent: 0, sendErrors: { EHOSTUNREACH: 40 } } });
  assert.deepEqual(await blocked.discover(), { ip: null, reached: false, errors: ['EHOSTUNREACH'] });
  assert.deepEqual(await network().findGateways('169.254.10.20'), []);
});

test('a read-only check asks the same car first, and searches again when it is another one or silent', async () => {
  const cars = { '169.254.7.118': 'WBAXX1234567890AB' };
  const phone = network({ answers: { gateway: '169.254.7.118' }, cars });
  await phone.check();
  assert.deepEqual(await phone.check(), { ip: '169.254.7.118', localAddress: '169.254.10.20' });
  assert.equal(phone.asked.length, 1);
  cars['169.254.7.118'] = 'WBADIFFERENT12345';
  await phone.check();
  assert.equal(phone.asked.length, 2);
  delete cars['169.254.7.118'];
  await phone.check();
  assert.equal(phone.asked.length, 3);
});

test('a gateway that names no VIN is never remembered', async () => {
  const phone = network({ answers: { gateway: '169.254.7.118' }, cars: { '169.254.7.118': null } });
  await phone.check();
  await phone.check();
  assert.equal(phone.asked.length, 2);
});

test('whatever changes the car searches the whole link, so a second car is seen', async () => {
  const answers = { gateway: '169.254.7.118' };
  const phone = network({ answers, cars: { '169.254.7.118': 'WBAXX1234567890AB' } });
  await phone.check();
  Object.assign(answers, { gateway: null, ambiguous: ['169.254.7.118', '169.254.8.8'] });
  assert.deepEqual(await phone.findGateways('169.254.10.20'), ['169.254.7.118', '169.254.8.8']);
  assert.equal((await phone.discover()).ip, null);
});

test('access is off only when no adapter may send: EHOSTUNREACH, not a refusal', async () => {
  const codes = results => async (_host, link) => results[link];
  const [wifi, cable] = ['192.168.1.20', '169.254.10.20'];
  const access = results => network({ touch: codes(results) }).access();
  assert.equal(await access({ [wifi]: 'EHOSTUNREACH', [cable]: 'EHOSTUNREACH' }), 'off');
  assert.equal(await access({ [wifi]: 'EHOSTUNREACH', [cable]: null }), 'on');
  assert.equal(await access({ [wifi]: 'ECONNREFUSED', [cable]: 'ECONNREFUSED' }), 'on');
  assert.equal(await network({ interfaces: { pdp_ip0: entry('10.40.1.2') } }).access(), 'on');
});

test('the car says its VIN, a silent one gives none', async () => {
  const phone = network({ answers: { gateway: '169.254.7.118' }, cars: { '169.254.7.118': 'WBAXX1234567890AB' } });
  assert.equal(await phone.vinOf({}), 'WBAXX1234567890AB');
  assert.equal(await network().vinOf({}), null);
});

test('where Node may not list the adapters, the list of the phone is used by connect, search and unlock', async () => {
  const refused = () => { throw Object.assign(new Error('Permission denied'), { code: 'EACCES' }); };
  const asked = [];
  const phone = createNetwork({ interfaces: refused, supplied: () => ({ wlan0: entry('169.254.10.20') }),
    sweep: async ({ localAddress }) => { asked.push(localAddress); return { ...nobody, gateway: '169.254.7.118' }; },
    identify: async ip => ({ ip, diagadr: '10', vin: 'WBAXX1234567890AB' }) });
  assert.deepEqual(phone.adapters().map(({ name, address }) => [name, address]), [['Wi-Fi', '169.254.10.20']]);
  assert.equal((await phone.discover()).localAddress, '169.254.10.20');
  assert.equal(await phone.vinOf(), 'WBAXX1234567890AB');
  assert.deepEqual(asked, ['169.254.10.20', '169.254.10.20']);
  const found = await phone.findHeadUnit({ probeHost: async () => 'SSH-2.0-OpenSSH' });
  assert.equal(found.localAddress, '169.254.10.20');
});
