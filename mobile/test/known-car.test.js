// SPDX-License-Identifier: GPL-3.0-only
// the app asks about a car that is not the one used last, before it does anything there
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { carStore, guardCar } = require('../node/known-car');
const { MINE, OTHER, app, folder, peer } = require('./car-app');

test('connecting asks once, reading and changing do not ask again', async t => {
  const phone = app(await folder(t), { vin: MINE, key: 'k1' });
  await phone.connect();
  assert.deepEqual(phone.questions, [{ vinEnd: MINE.slice(-7), before: null }]);
  for (const operation of ['status', 'install', 'uninstall']) await phone.call('operate', { operation });
  await phone.call('restart');
  assert.equal(phone.questions.length, 1);
  assert.deepEqual(phone.done, ['status', 'install', 'uninstall', 'restart']);
});

test('the car used last does not ask in the next session, another one does', async t => {
  const path = await folder(t);
  const first = app(path, { vin: MINE, key: 'k1' });
  await first.call('ssh-unlock', {});
  const second = app(path, { vin: MINE, key: 'k2' });
  await second.connect();
  await second.call('operate', { operation: 'install' });
  assert.deepEqual(second.questions, []);
  const third = app(path, { vin: OTHER, key: 'k1' });
  await third.connect();
  await third.call('operate', { operation: 'install' });
  assert.deepEqual(third.questions, [{ vinEnd: OTHER.slice(-7), before: MINE.slice(-7) }]);
});

test('a no ends the connection before the Manager gets it, and the next try asks again', async t => {
  const path = await folder(t);
  const phone = app(path, { vin: OTHER, key: 'k1' }, false);
  await assert.rejects(phone.connect(), /Nothing was changed/);
  await assert.rejects(phone.connect(), /Nothing was changed/);
  assert.deepEqual([phone.closed, phone.questions.length], [['k1', 'k1'], 2]);
  assert.deepEqual(await fs.readdir(path), []);
});

test('without a VIN the SSH key stands for the car, and never for one known by VIN', async t => {
  const path = await folder(t);
  await app(path, { vin: MINE, key: 'k1' }).call('ssh-unlock', {});
  const phone = app(path, { vin: null, key: 'k1' });
  await phone.connect();
  await phone.call('operate', { operation: 'install' });
  assert.deepEqual(phone.questions, [{ vinEnd: null, before: MINE.slice(-7) }]);
  const again = app(path, { vin: null, key: 'k1' });
  await again.connect();
  await again.call('restart');
  assert.deepEqual(again.questions, []);
});

test('Open SSH and Close SSH need a car that says which one it is', async t => {
  const phone = app(await folder(t), { vin: null, key: 'k1' });
  assert.match((await phone.call('ssh-unlock', {})).error, /Nothing was sent/);
  assert.match((await phone.call('ssh-restore')).error, /Nothing was sent/);
  assert.deepEqual([phone.done, phone.questions], [[], []]);
});

test('a yes counts only for the connection it was asked on', async t => {
  let again = true;
  const phone = app(await folder(t), { vin: MINE, key: 'k1' }, async () => {
    if (again) {
      again = false;
      phone.connect().catch(() => {});
      await new Promise(setImmediate);
    }
    return true;
  });
  await assert.rejects(phone.connect(), /connection changed/);
  assert.deepEqual(phone.closed.includes('k1'), true);
});

test('the file holds a SHA-256 and the last seven characters, not the VIN', async t => {
  const path = await folder(t);
  await app(path, { vin: MINE, key: 'k1' }).call('ssh-unlock', {});
  const text = await fs.readFile(join(path, 'last-car.json'), 'utf8');
  assert.doesNotMatch(text, new RegExp(MINE));
  const { by, hash, end } = JSON.parse(text);
  assert.deepEqual([by, hash.length, end], ['vin', 64, MINE.slice(-7)]);
});

test('Open SSH goes only to the car that was confirmed, read on the same connection', async t => {
  const phone = { vin: MINE };
  const closed = [];
  const reply = vin => Buffer.concat([Buffer.from('62f190', 'hex'), Buffer.from(vin, 'latin1')]);
  const guard = guardCar({
    store: carStore(await folder(t)), ask: async () => true, vinOf: async () => MINE,
    transport: async ip => ({ request: async () => reply(phone.vin), close: () => closed.push(ip) }),
  });
  const opened = [];
  const openSsh = guard.bound(async ({ connectTransport }) => {
    const client = await connectTransport('169.254.7.118', '169.254.10.20');
    opened.push(client);
  });
  const unlock = guard.wrap('installer:ssh-unlock', async () => {
    await openSsh({});
    return { value: 'open' };
  });
  assert.deepEqual(await unlock({}, peer), { value: 'open' });
  phone.vin = OTHER;
  await assert.rejects(unlock({}, peer), /Nothing was changed on this car/);
  assert.deepEqual([opened.length, closed], [1, ['169.254.7.118']]);
});

test('an error without a text stops the change too', async t => {
  const guard = guardCar({ store: carStore(await folder(t)), vinOf: async () => MINE,
    ask: async () => { throw new Error(''); } });
  let sent = 0;
  const unlock = guard.wrap('installer:ssh-unlock', async () => { sent += 1; });
  assert.match((await unlock({}, peer)).error, /could not be checked/);
  assert.equal(sent, 0);
});
