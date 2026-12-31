// SPDX-License-Identifier: GPL-3.0-only
// light, dark or as the system: what the choice does, and that every colour has a dark value that can be read
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const { start } = require('../src/renderer/appearance');

const css = name => readFileSync(join(__dirname, '../src/renderer', name), 'utf8');
const colours = text => Object.fromEntries([...text.matchAll(/^\s*(--[\w-]+): (#\w{6});/gm)].map(m => [m[1], m[2]]));
const LIGHT = colours(css('styles.css'));
const DARK = colours(css('dark.css'));

function page({ saved, first, dark = false } = {}) {
  const select = Object.assign(new EventTarget(), { value: '' });
  const document = Object.assign(new EventTarget(), { documentElement: { dataset: first ? { appearance: first } : {} }, getElementById: () => select });
  const system = Object.assign(new EventTarget(), { matches: dark });
  const store = new Map(saved ? [['appearance', saved]] : []);
  const storage = { getItem: key => store.get(key) ?? null, setItem: (key, value) => store.set(key, value) };
  start({ document, storage, system });
  document.dispatchEvent(new Event('DOMContentLoaded'));
  const choose = value => { select.value = value; select.dispatchEvent(new Event('change')); };
  const turn = matches => { system.matches = matches; system.dispatchEvent(new Event('change')); };
  return { choose, document, select, store, turn, theme: () => document.documentElement.dataset.theme };
}

test('without a choice the page is light, as before', () => {
  const { select, theme } = page({ dark: true });
  assert.deepEqual([select.value, theme()], ['light', 'light']);
});

test('a page that asks for it follows the system until a choice is made', () => {
  const { select, theme, turn } = page({ first: 'auto', dark: true });
  assert.deepEqual([select.value, theme()], ['auto', 'dark']);
  turn(false);
  assert.equal(theme(), 'light');
});

test('a choice is kept and the system no longer changes it', () => {
  const { choose, store, theme, turn } = page();
  choose('dark');
  turn(false);
  assert.deepEqual([theme(), store.get('appearance')], ['dark', 'dark']);
  assert.equal(page({ saved: 'dark' }).theme(), 'dark');
  assert.equal(page({ saved: 'light', dark: true }).theme(), 'light');
  assert.equal(page({ saved: 'pink' }).select.value, 'light');
});

test('a change is announced after the page has it', () => {
  const { choose, document, theme } = page();
  const heard = [];
  document.addEventListener('appearance', () => heard.push(theme()));
  choose('dark');
  assert.deepEqual(heard, ['dark']);
});

test('every colour has a dark value and no rule brings its own', () => {
  assert.deepEqual(Object.keys(DARK).sort(), Object.keys(LIGHT).sort());
  const rules = css('styles.css').replace(/:root \{[^}]*\}/, '').split('\n');
  const own = rules.filter(line => /(background|color|border|shadow)[^;]*#[0-9a-f]{3,6}\b/i.test(line));
  // behind pictures of the iDrive screen and in the picture viewer the colour stays the same
  assert.deepEqual(own.filter(line => !/#111|\.viewer|rgba\(255/.test(line)), []);
});

const channel = value => value <= 0.03928 ? value / 12.92 : ((value + 0.055) / 1.055) ** 2.4;
function brightness(hex) {
  const [red, green, blue] = [1, 3, 5].map(at => channel(parseInt(hex.slice(at, at + 2), 16) / 255));
  return 0.2126 * red + 0.7152 * green + 0.0722 * blue;
}
function contrast(a, b) {
  const [low, high] = [brightness(a), brightness(b)].sort((x, y) => x - y);
  return (high + 0.05) / (low + 0.05);
}

test('dark text has a contrast of at least 4.5', () => {
  const pairs = [['--on-text', '--text'], ['--on-text', '--text-hover'], ['--good', '--good-bg'],
    ['--info', '--info-bg'], ['--bad', '--bad-bg'], ['--warn', '--warn-bg'], ['--muted', '--chip'],
    ['--muted', '--bad-bg'], ...['--page', '--side', '--card'].flatMap(back =>
      ['--text', '--muted', '--accent', '--good', '--bad'].map(front => [front, back]))];
  const weak = pairs.filter(([front, back]) => contrast(DARK[front], DARK[back]) < 4.5);
  assert.deepEqual(weak, []);
});
