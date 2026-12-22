// SPDX-License-Identifier: GPL-3.0-only
// the access check must leave deferred removals for a regular connection
const assert = require('node:assert/strict');
const { after, before, test } = require('node:test');
const { HMI } = require('#nbt/phone/paths');
const { openManager, RAM } = require('../tools/qnx/window');

const reads = ['uname -s; uname -m; uname -r', "test -d '/var/opt/hmi/data/rw'"];
let manager;

before(async () => { manager = await openManager('access'); });
after(() => manager?.stop());

async function check(mode = 'available') {
  const start = manager.sent.length;
  const attempted = [];
  manager.hooks.before = (command, session) => {
    attempted.push(command);
    assert.equal(command, reads[attempted.length - 1]);
    if (mode === 'interrupted' && command === reads[1]) session.close();
  };
  try {
    if (mode === 'interrupted') {
      await assert.rejects(manager.checkAccess());
    } else if (mode === 'missing') {
      await assert.rejects(manager.checkAccess(), /HMI data directory is unavailable/i);
    } else {
      const { system, hmi } = await manager.checkAccess();
      assert.match(system, /^QNX 6\.5\.\d+ x86(?:pc)?$/);
      assert.equal(hmi, true);
    }
    assert.equal(manager.session().closed, true);
    await assert.rejects(manager.operate('boost-and-torque', 'status'), /Connect to the head unit first/);
    assert.deepEqual(attempted, reads);
    const sent = manager.sent.slice(start);
    assert.deepEqual(sent[0], { command: reads[0], code: 0, stderr: '' });
    if (mode !== 'interrupted') {
      assert.deepEqual(sent[1], { command: reads[1], code: mode === 'missing' ? 1 : 0, stderr: '' });
    }
  } finally {
    delete manager.hooks.before;
  }
}

test('checking an empty HMI directory leaves no open session', () => check());

test('a missing HMI directory closes the session without creating the directory', async () => {
  await manager.shell(`mv '${HMI}' '${HMI}.saved'`);
  try {
    await check('missing');
    await assert.rejects(manager.connect(), /HMI data directory is unavailable/i);
    assert.equal(manager.session().closed, true);
    await manager.shell(`test ! -e '${HMI}'`);
  } finally {
    await manager.shell(`mv '${HMI}.saved' '${HMI}'`);
  }
});

test('the access check never resumes removal, even after a restart or an interrupted check', async () => {
  const pending = HMI + '/.mynbt-remove-boost-and-torque';
  const live = RAM + '/.mynbt-remove-boost-and-torque';
  await manager.shell(`touch '${live}' && touch '${pending}'`);
  await check();
  await manager.shell(`test -e '${live}' && test -e '${pending}'`);
  await manager.restart();
  await manager.shell(`test ! -e '${live}' && test -e '${pending}'`);
  await check('interrupted');
  await manager.shell(`test -e '${pending}'`);
  await check();
  await manager.shell(`test -e '${pending}'`);
});
