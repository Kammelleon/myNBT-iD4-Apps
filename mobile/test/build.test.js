// SPDX-License-Identifier: GPL-3.0-only
// the phone build contains the Manager's own files, unchanged, and starts without a JIT compiler
const assert = require('node:assert/strict');
const { execFile } = require('node:child_process');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { after, before, test } = require('node:test');
const { promisify } = require('node:util');
const { ROOT, packed } = require('../build/manager-files');
const { patched } = require('../build/ssh2-patch');
const { build } = require('../build');
const { WORDS, reword } = require('../build/wording');

const run = promisify(execFile);
let dist;
before(async () => {
  dist = await fs.mkdtemp(join(tmpdir(), 'phone-build-'));
  await build(dist, { payload: undefined });
});
after(() => fs.rm(dist, { recursive: true, force: true }));

const read = (...path) => fs.readFile(join(...path));

test('the files of the Manager are changed only in the listed words', async () => {
  for (const file of await packed()) {
    if (file === 'package.json' || file.startsWith('build/')) continue;
    const page = 'manager/src/renderer/';
    const built = file.startsWith(page) ? join(dist, file.slice(page.length)) :
      file.startsWith('docs/images/') ? join(dist, 'pictures', file) : join(dist, 'nodejs', file);
    if (file === page + 'index.html' || file.startsWith('manager/assets/')) continue;
    const own = await read(ROOT, file);
    const wanted = WORDS[file] ? Buffer.from(reword(file, own.toString())) : own;
    assert.ok(wanted.equals(await read(built)), file);
  }
});

test('the page keeps the body and every script of the Manager', async () => {
  const [own, built] = await Promise.all([read(ROOT, 'manager/src/renderer/index.html'), read(dist, 'index.html')]);
  const body = html => html.toString().slice(html.indexOf('<body>'));
  const scripts = html => [...html.toString().matchAll(/<script[^>]*src="([^"]+)"/g)].map(([, name]) => name);
  assert.match(built.toString(), /<html lang="en" data-appearance="auto">/);
  assert.equal(body(built), body(reword('manager/src/renderer/index.html', own.toString())));
  assert.deepEqual(scripts(built).filter(name => scripts(own).includes(name)), scripts(own));
  assert.doesNotMatch(built.toString(), /file:|connect-src/);
});

test('only the listed files of ssh2 are changed', async () => {
  const from = join(ROOT, 'node_modules/ssh2/lib');
  for (const entry of await fs.readdir(from, { recursive: true, withFileTypes: true })) {
    if (!entry.isFile()) continue;
    const name = join(entry.parentPath, entry.name).slice(from.length + 1);
    const same = (await read(from, name)).equals(await read(dist, 'nodejs/node_modules/ssh2/lib', name));
    assert.equal(same, !patched.has('lib/' + name), name);
  }
});

test('it starts without a JIT compiler and lists every app with its picture', async () => {
  const script = `const { start } = require('${join(dist, 'nodejs/mobile/node/start.js')}');
    const post = message => { if (message.kind === 'reply') console.log(JSON.stringify(message)); };
    start({ userData: '${join(dist, 'user')}', system: { post } }).call({ id: 1, channel: 'installer:initialize' });`;
  const { stdout } = await run(process.execPath, ['--jitless', '-e', script]);
  const { value } = JSON.parse(stdout);
  const { discoverApps } = require('#main/apps');
  assert.deepEqual(value.apps.map(({ id }) => id), [...discoverApps(ROOT).keys()]);
  assert.equal(value.consent, false);
  for (const { image, changed } of value.apps) {
    await fs.stat(join(dist, image));
    assert.match(changed, /^20\d\d-/);
  }
});
