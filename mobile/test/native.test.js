// SPDX-License-Identifier: GPL-3.0-only
// requests from Node to the phone's system travel through the page, a full VIN does not
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { createNative } = require('../node/native');

const VIN = 'WBAXX1234567890AB';

async function start(t, answer) {
  const folder = await fs.mkdtemp(join(tmpdir(), 'phone-native-'));
  t.after(() => fs.rm(folder, { recursive: true, force: true }));
  const posted = [];
  const native = createNative({ folder, post: message => {
    posted.push(message);
    answer?.(message, native);
  } });
  return { folder, native, posted };
}

test('answers reach their own request, errors reject it', async t => {
  const { native, posted } = await start(t);
  const [first, second] = [native.ask('share', { path: '/a' }), native.ask('openLink', { url: 'x' })];
  native.answer({ id: posted[1].id, error: 'refused' });
  native.answer({ id: posted[0].id, value: { done: true } });
  native.answer({ id: 'unknown', value: 1 });
  assert.deepEqual(await first, { done: true });
  await assert.rejects(second, /refused/);
  assert.deepEqual(posted.map(({ kind, name }) => [kind, name]), [['native', 'share'], ['native', 'openLink']]);
});

// what the phone's system does with the question: it writes the answer over it
const decide = reply => async ({ id, args }, link) => {
  if (reply !== undefined) await fs.writeFile(args.path, reply);
  link.answer({ id, value: {} });
};

test('the VIN of the Close SSH question is in no message to the page', async t => {
  let question;
  const { folder, native, posted } = await start(t, async (message, link) => {
    question = JSON.parse(await fs.readFile(message.args.path, 'utf8'));
    await decide('{"confirmed":true}')(message, link);
  });
  assert.equal(await native.confirmForceClose({ vin: VIN, address: '169.254.199.99' }), true);
  assert.deepEqual(question, { vin: VIN, address: '169.254.199.99' });
  assert.doesNotMatch(JSON.stringify(posted), new RegExp(VIN));
  assert.deepEqual(await fs.readdir(folder), []);
});

test('a yes that only the page sent does not count', async t => {
  const { native } = await start(t, ({ id }, link) => link.answer({ id, value: { confirmed: true } }));
  assert.equal(await native.confirmForceClose({ vin: VIN, address: 'x' }), false);
});

test('a question left behind by an app that was ended is deleted at the next start', async t => {
  const { folder } = await start(t);
  await fs.mkdir(folder);
  await fs.writeFile(join(folder, 'old.json'), JSON.stringify({ vin: VIN }));
  createNative({ folder, post: () => {} });
  await assert.rejects(fs.stat(join(folder, 'old.json')), { code: 'ENOENT' });
});

test('anything but a clear yes leaves SSH as it is', async t => {
  for (const reply of ['{"confirmed":false}', '{}', '{"confirmed":"true"}', '', undefined]) {
    const { folder, native } = await start(t, decide(reply));
    assert.equal(await native.confirmForceClose({ vin: VIN, address: 'x' }), false);
    assert.deepEqual(await fs.readdir(folder), []);
  }
  const { native } = await start(t, ({ id }, link) => link.answer({ id, error: 'gone' }));
  assert.equal(await native.confirmForceClose({ vin: VIN, address: 'x' }), false);
});
