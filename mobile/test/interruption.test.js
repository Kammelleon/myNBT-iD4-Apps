// SPDX-License-Identifier: GPL-3.0-only
// the phone locks in the middle of a change on the simulated car: what the app says and what the head unit has
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { DISCLAIMER_CHECKS } = require('#main/consent');
const { LOGIN, page, start } = require('./preview-page');

const INSTALL = { id: 'boost-and-torque', operation: 'install', settings: { dids: { 12: 'MEVD172' } } };
const ABANDONED = '/fs/ram3/mynbt-manager.lock';

async function connected(t) {
  const { base, preview } = await start(t, { gatewayPort: 0 });
  const call = await page(t, base);
  await call('initialize');
  await call('consent', { checks: DISCLAIMER_CHECKS });
  await call('ssh-unlock', {});
  await call('connect', LOGIN);
  return { call, car: preview.car, session: preview.session };
}

// the screen locks, the connection breaks at a command with this text, and the person comes back
async function lockedDuring({ car, session }, text, work) {
  car.faults.set('drop-on', text);
  const before = car.commands.length;
  const answer = work().then(value => ({ value }), error => ({ error: error.message }));
  while (car.commands.length === before) await new Promise(setImmediate);
  session.pause({ release: () => {} });
  const result = await answer;
  await session.resume();
  return result;
}

test('an install that was cut is interrupted, not installed, and works the next time', async t => {
  const phone = await connected(t);
  const { error } = await lockedDuring(phone, 'cat > ', () => phone.call('operate', INSTALL));
  assert.equal(error, 'Interrupted. Connect again to see what is on the head unit.');
  await phone.car.shell(`rm -rf '${ABANDONED}'`);
  // without the armed flag the page shows Incomplete
  assert.ok(!(await phone.call('connect', LOGIN))[INSTALL.id].flags?.armed);
  await phone.call('operate', INSTALL);
  assert.ok((await phone.call('operate', { id: INSTALL.id, operation: 'status' })).flags.armed);
});

test('a lock left behind stops the next change and says so', async t => {
  const phone = await connected(t);
  await lockedDuring(phone, 'cat > ', () => phone.call('operate', INSTALL));
  await phone.call('connect', LOGIN);
  await assert.rejects(phone.call('operate', INSTALL), /Another Manager holds the lock/);
  await assert.rejects(phone.call('restart'), /Another Manager holds the lock/);
});

test('a removal that was cut is interrupted', async t => {
  const phone = await connected(t);
  await phone.call('operate', INSTALL);
  const removal = () => phone.call('operate', { id: INSTALL.id, operation: 'uninstall' });
  assert.match((await lockedDuring(phone, 'touch ', removal)).error, /^Interrupted\./);
});

test('no restart leaves the phone while another app is in front', async t => {
  const phone = await connected(t);
  phone.session.pause({ release: () => {} });
  await assert.rejects(phone.call('restart'), /^Error: Restart not sent/);
  const reset = () => phone.car.uds.includes('1101') || phone.car.commands.some(command => /nbt_reset/.test(command));
  assert.equal(reset(), false);
  await phone.session.resume();
  await phone.call('restart').catch(() => {});
  assert.equal(reset(), true);
});

test('a session that ended while the phone was locked is not shown as connected', async t => {
  const phone = await connected(t);
  phone.session.pause({ release: () => {} });
  phone.car.dropSessions();
  await phone.session.resume();
  const status = phone.call('operate', { id: INSTALL.id, operation: 'status' });
  await assert.rejects(status, /Connect to the head unit first/);
});
