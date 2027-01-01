// SPDX-License-Identifier: GPL-3.0-only
// the phone app in a browser, from the disclaimer to an installed page on the simulated car
const assert = require('node:assert/strict');
const http = require('node:http');
const { test } = require('node:test');
const { DISCLAIMER_CHECKS } = require('#main/consent');
const { LOGIN, page, start } = require('./preview-page');

test('from the disclaimer to an installed page', async t => {
  const { base, preview } = await start(t);
  const call = await page(t, base);
  assert.equal((await call('initialize')).consent, false);
  await assert.rejects(call('ssh-unlock', {}), /Accept the disclaimer first/);
  assert.deepEqual(preview.car.uds, []);
  await call('consent', { checks: DISCLAIMER_CHECKS });
  await call('ssh-unlock', {});
  assert.equal((await call('connect', LOGIN))['boost-and-torque'].installed, false);
  const install = { id: 'boost-and-torque', operation: 'install', settings: { dids: { 12: 'MEVD172' } } };
  await call('operate', install);
  assert.equal((await call('operate', { id: 'boost-and-torque', operation: 'status' })).installed, true);
});

test('a no about the car sends nothing to it', async t => {
  const { base, preview } = await start(t);
  const call = await page(t, base, false);
  await call('initialize');
  await call('consent', { checks: DISCLAIMER_CHECKS });
  await assert.rejects(call('ssh-unlock', {}), /Nothing was changed/);
  assert.ok(preview.car.uds.length > 0);
  assert.ok(preview.car.uds.every(request => request.startsWith('22') || request === '3103a0b0'), preview.car.uds);
});

test('a no about an unlocked car leaves its head unit alone', async t => {
  const { base, preview } = await start(t, { ssh: 'open', gatewayPort: 0 });
  const call = await page(t, base, false);
  await call('initialize');
  await call('consent', { checks: DISCLAIMER_CHECKS });
  await assert.rejects(call('connect', LOGIN), /Nothing was changed/);
  assert.deepEqual(preview.car.commands, []);
  await assert.rejects(call('identify'), /Connect to the head unit first/);
});

test('a restart ends the session and the head unit comes back', async t => {
  const { base, preview } = await start(t);
  const call = await page(t, base);
  await call('initialize');
  await call('consent', { checks: DISCLAIMER_CHECKS });
  await call('ssh-unlock', {});
  await call('connect', LOGIN);
  await call('restart');
  assert.equal(preview.car.uds.at(-1), '1101');
  await assert.rejects(call('operate', { id: 'boost-and-torque', operation: 'status' }));
});

function status(base, path, headers) {
  return new Promise((resolve, reject) => {
    const answered = response => {
      response.resume();
      resolve(response.statusCode);
    };
    http.get(base + path, { headers }, answered).on('error', reject);
  });
}

test('the preview answers only its own page and keeps the Node files to itself', async t => {
  const { base } = await start(t);
  assert.equal(await status(base, '/', {}), 200);
  assert.equal(await status(base, '/', { host: 'evil.example' }), 403);
  assert.equal(await status(base, '/events', { origin: 'https://evil.example' }), 403);
  assert.equal(await status(base, '/nodejs/package.json', {}), 404);
  assert.equal(await status(base, '/..%2f..%2fetc/passwd', {}), 404);
});
