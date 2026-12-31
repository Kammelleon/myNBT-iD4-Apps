// SPDX-License-Identifier: GPL-3.0-only
// the example of the iOS question says what iOS will say, and nobody can press it
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join, resolve } = require('node:path');
const { test } = require('node:test');
const vm = require('node:vm');

const MOBILE = resolve(__dirname, '..');
const read = name => readFileSync(join(MOBILE, name), 'utf8');

function example() {
  const element = (name, text = '', className = '') => {
    const made = { name, text, className, children: [], append: (...parts) => made.children.push(...parts) };
    return made;
  };
  const context = vm.createContext({});
  context.window = context;
  context.phoneDialog = { element };
  vm.runInContext(read('www/ios-question.js'), context);
  return context.iosQuestion();
}
const all = part => [part, ...part.children.flatMap(all)];

test('it has the name and the reason that iOS takes from the app', () => {
  const plist = read('native/ios/App/App/Info.plist');
  const value = key => new RegExp(`<key>${key}</key>\\s*<string>([^<]+)</string>`).exec(plist)[1];
  const texts = all(example()).map(({ text }) => text);
  assert.ok(texts.includes(value('NSLocalNetworkUsageDescription')));
  assert.ok(texts.includes(`Allow “${value('CFBundleDisplayName')}” to find devices on local networks?`));
});

test('it is marked as an example and has nothing to press', () => {
  const parts = all(example());
  assert.ok(parts.some(({ text }) => /^Example/.test(text)));
  assert.equal(parts.some(({ name }) => ['button', 'a', 'input'].includes(name)), false);
});
