// SPDX-License-Identifier: GPL-3.0-only
// what the app says when the phone was locked or another app was in front
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { sessionGuard } = require('../node/session-guard');

const LOST = 'SSH error: Connection lost.';
const turn = () => new Promise(setImmediate);

// answers: what the head unit says to the check after the return
async function phone({ answers = async () => ({ code: 0 }) } = {}) {
  const posted = [];
  const state = { lost: 0, released: 0, checks: 0 };
  const guard = sessionGuard({ post: message => posted.push(message), limit: 20 });
  const connect = guard.watch(async (_options, _log, lost) => {
    state.drop = lost;
    return { execute: () => { state.checks += 1; return answers(); }, close: () => {} };
  });
  const run = (channel, work, args) => guard.wrap('installer:' + channel, work)(args, {});
  const lock = { release: () => { state.released += 1; } };
  await connect({}, () => {}, () => { state.lost += 1; });
  return { guard, lock, posted, run, state };
}

function held() {
  const { promise, resolve } = Promise.withResolvers();
  return { work: () => promise, finish: resolve };
}

test('a change that lost its connection behind a locked screen is interrupted', async () => {
  for (const operation of ['install', 'uninstall', 'select-slot', 'remove-slot']) {
    const { guard, lock, run, state } = await phone();
    const change = held();
    const answer = run('operate', change.work, { operation });
    guard.pause(lock);
    state.drop();
    await guard.resume();
    change.finish({ error: LOST });
    assert.deepEqual(await answer, { error: 'Interrupted. Connect again to see what is on the head unit.' });
  }
});

test('a change that survived the locked screen keeps its answer, also a refusal', async () => {
  for (const said of [{ value: { installed: true } }, { error: 'Another Manager holds the lock.' }]) {
    const { guard, lock, run } = await phone();
    const change = held();
    const answer = run('operate', change.work, { operation: 'install' });
    guard.pause(lock);
    await guard.resume();
    change.finish(said);
    assert.deepEqual(await answer, said);
  }
});

test('a connection lost with the app in front keeps the words of the Manager', async () => {
  const { run, state } = await phone();
  const answer = run('operate', async () => { state.drop(); return { error: LOST }; }, { operation: 'install' });
  assert.deepEqual(await answer, { error: LOST });
});

test('opening and closing SSH lead to Check SSH and are not repeated', async () => {
  for (const channel of ['ssh-unlock', 'ssh-restore', 'ssh-force-close']) {
    const { guard, lock, run } = await phone();
    const change = held();
    let calls = 0;
    const answer = run(channel, () => { calls += 1; return change.work(); });
    guard.pause(lock);
    await guard.resume();
    change.finish({ error: 'No answer.' });
    assert.match((await answer).error, /^Interrupted\. Press Check SSH before you try again\. \(No answer\.\)/);
    assert.equal(calls, 1);
  }
});

test('a restart that was interrupted is unconfirmed, and none is sent from the background', async () => {
  const { guard, lock, run, state } = await phone();
  const change = held();
  const answer = run('restart', change.work);
  guard.pause(lock);
  let sent = 0;
  const restart = guard.inFront(async () => { sent += 1; });
  await assert.rejects(restart(), /Restart not sent\./);
  state.drop();
  await guard.resume();
  change.finish({ error: LOST });
  assert.match((await answer).error, /^Restart not confirmed\. The app was interrupted/);
  await restart();
  assert.equal(sent, 1);
});

test('the phone may sleep at once when nothing runs, otherwise after the work', async () => {
  const { guard, lock, run, state } = await phone();
  guard.pause(lock);
  assert.equal(state.released, 1);
  await guard.resume();
  const change = held();
  const answer = run('operate', change.work, { operation: 'install' });
  guard.pause(lock);
  assert.equal(state.released, 1);
  change.finish({ value: {} });
  await answer;
  assert.equal(state.released, 2);
});

test('after the return the session is checked before the page shows it', async () => {
  const { guard, lock, posted, state } = await phone();
  guard.pause(lock);
  await guard.resume();
  assert.deepEqual(posted.map(({ name, data }) => [name, data]), [['phone:checking', true], ['phone:checking', false]]);
  assert.deepEqual([state.checks, state.lost], [1, 0]);
});

test('a session that does not answer is lost, once', async () => {
  const { guard, lock, posted, state } = await phone({ answers: () => new Promise(() => {}) });
  guard.pause(lock);
  await guard.resume();
  state.drop();
  assert.equal(state.lost, 1);
  assert.equal(posted.at(-1).data, false);
  guard.pause(lock);
  await guard.resume();
  assert.equal(state.checks, 1);
});

test('a command that found no answer after the return counts as a lost connection', async () => {
  const { guard, lock, run, state } = await phone({ answers: () => new Promise(() => {}) });
  const change = held();
  const answer = run('operate', change.work, { operation: 'install' });
  guard.pause(lock);
  await guard.resume();
  change.finish({ error: 'Timeout: cat' });
  assert.match((await answer).error, /^Interrupted\./);
  assert.equal(state.lost, 1);
});

test('a running change is not disturbed by the check', async () => {
  const { guard, lock, run, state } = await phone();
  const change = held();
  const answer = run('operate', change.work, { operation: 'install' });
  guard.pause(lock);
  await guard.resume();
  await turn();
  assert.equal(state.checks, 0);
  change.finish({ value: {} });
  await answer;
});
