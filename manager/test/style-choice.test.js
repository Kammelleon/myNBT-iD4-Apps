// SPDX-License-Identifier: GPL-3.0-only
// the look of an app: its folder in the build, the word kept on the head unit and the pictures in app.json
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join, resolve } = require('node:path');
const { test } = require('node:test');
const { fileURLToPath } = require('node:url');
const { discoverApps } = require('#main/apps');
const { STYLES, chosenStyle, parseStyle, prepareStyle, styleFolder } = require('#nbt/style-choice');

const root = resolve(__dirname, '../..');
const app = { styles: [{ id: 'basic' }, { id: 'bars' }] };

test('the default style lies in the app\'s folder, another one inside it', () => {
  assert.equal(chosenStyle(app), 'basic');
  assert.equal(styleFolder(app, 'payload'), 'payload');
  assert.equal(styleFolder(app, 'payload', 'basic'), 'payload');
  assert.equal(styleFolder(app, 'payload', 'bars'), join('payload', 'bars'));
  assert.equal(styleFolder({}, 'payload', 'bars'), 'payload');
  for (const style of ['../bars', 'gauges', '']) assert.throws(() => styleFolder(app, 'payload', style), /Unknown style/);
});

test('one word is written and read back; anything else is an unknown style', () => {
  for (const style of STYLES) assert.equal(parseStyle(prepareStyle({ style })), style);
  assert.equal(prepareStyle({}), null);
  assert.equal(prepareStyle(), null);
  for (const style of ['neon', '', 'bars\nrm', '../bars']) assert.throws(() => prepareStyle({ style }), /Unknown style/);
  for (const data of [null, '', 'bars now\n', 'BARS\n', 'bars\n\n']) assert.equal(parseStyle(data && Buffer.from(data)), null);
});

test('every style of an app has its folder, and a picture of its own', async () => {
  const styled = [...discoverApps(root).values()].filter(({ styles }) => styles);
  assert.ok(styled.length);
  const pictures = new Set();
  for (const { id, image, styles } of styled) {
    assert.equal(styles[0].image, image, id);
    for (const { id: style, image: picture } of styles) {
      await fs.access(join(root, 'apps', id, style, 'layout.py'));
      pictures.add((await fs.readFile(fileURLToPath(picture))).toString('base64'));
    }
  }
  assert.equal(pictures.size, styled.flatMap(({ styles }) => styles).length);
});
