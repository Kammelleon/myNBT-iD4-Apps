// SPDX-License-Identifier: GPL-3.0-only
// the phone's page speaks of the phone, and a text that the Manager changed stops the build
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const vm = require('node:vm');
const { build } = require('../build');
const { reword, WORDS } = require('../build/wording');

test('no text of the built phone app speaks of a PC or of Windows', async t => {
  const dist = await fs.mkdtemp(join(tmpdir(), 'phone-words-'));
  t.after(() => fs.rm(dist, { recursive: true, force: true }));
  await build(dist, { payload: undefined });
  for (const name of await fs.readdir(dist)) {
    if (!/\.(js|html)$/.test(name) || name === 'phone.js') continue;
    const lines = (await fs.readFile(join(dist, name), 'utf8')).split('\n');
    const left = lines.filter(line => !/^\s*(\/\/|<!--)/.test(line) && /\b(PC|Windows)\b/.test(line));
    assert.deepEqual(left, [], name);
  }
});

test('a text that is missing or there twice stops the build', () => {
  const [file, [[from, to]]] = Object.entries(WORDS)[0];
  const all = WORDS[file].map(([text]) => text).join('\n');
  assert.equal(reword(file, all).includes(to), true);
  assert.throws(() => reword(file, 'another text'), /has changed/);
  assert.throws(() => reword(file, all + from), /has changed/);
});

test('the messages that only the phone has get a title of their own', async () => {
  const file = 'manager/src/renderer/explain.js';
  const context = vm.createContext({});
  vm.runInContext(reword(file, await fs.readFile(join(__dirname, '../..', file), 'utf8')), context);
  const title = text => context.explainError(text).title;
  assert.equal(title('Nothing was sent to this car. Connect the phone to your own car.'), 'Stopped, nothing was sent');
  assert.equal(title('The car did not say which one it is. Nothing was sent.'), 'The car did not say which one it is');
  assert.equal(title('The connection changed while the app asked. Nothing was sent.'), 'The connection changed');
  assert.equal(title('Interrupted. Connect again to see what is on the head unit.'), 'Interrupted');
  assert.equal(title('Restart not sent. The app was not in front.'), 'Restart not sent');
  assert.match(context.explainError('Another Manager holds the lock. If abandoned').advice, /volume knob/);
  assert.equal(title('The app has no access to devices on your network.'), 'No access to your network');
});
