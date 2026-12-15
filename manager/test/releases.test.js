// SPDX-License-Identifier: GPL-3.0-only
// the GitHub release list and its downloads against a pretend GitHub
const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { releaseStore } = require('#main/releases');

const app = { id: 'phone-app', releases: { repository: 'maker/package', asset: '-python.zip' },
  loadPackage: data => ({ providers: String(data).slice('package '.length) + '+CLEAN', data }) };
const FILES = 'https://github.com/maker/package/releases/download/';
const contents = version => Buffer.from('package ' + version);
const sha256 = data => createHash('sha256').update(data).digest('hex');

function release(version, changes = {}, file = {}) {
  const data = contents(version);
  return { tag_name: 'v' + version, draft: false, published_at: version.slice(0, 10).replaceAll('.', '-') + 'T10:00:00Z',
    body: 'Notes of ' + version, ...changes, assets: [
      { name: `Installer-${version}-windows.exe`, size: 1, digest: 'sha256:' + '0'.repeat(64), browser_download_url: FILES + 'x' },
      { name: `Installer-${version}-python.zip`, size: data.length, digest: 'sha256:' + sha256(data),
        browser_download_url: FILES + 'v' + version + '/p.zip', ...file }] };
}

const VERSIONS = ['2026.12.14.48-be19f03d', '2026.12.12.45-0a1b2c3d', '2026.12.10.41-4e5f6a7b'];

async function setup(t) {
  const folder = await fs.mkdtemp(join(__dirname, 'releases-'));
  t.after(() => fs.rm(folder, { force: true, recursive: true }));
  const github = { online: true, answer: VERSIONS.map(version => release(version)).reverse(), asked: [],
    file: url => contents(/download\/v(.+)\/p\.zip$/.exec(url)[1]) };
  async function fetch(url) {
    github.asked.push(url);
    if (!github.online) throw new Error('net::ERR_INTERNET_DISCONNECTED');
    if (url.startsWith('https://api.github.com/')) return Response.json(github.answer, { status: github.status ?? 200 });
    return new Response(github.file(url));
  }
  return { folder, github, store: releaseStore({ folder, fetch }) };
}

const names = list => list.releases.map(({ version }) => version);

test('lists the newest usable releases first and asks GitHub only for a refresh', async t => {
  const { github, store } = await setup(t);
  assert.deepEqual(await store.list(app), { checked: null, problem: undefined, releases: [] });
  assert.deepEqual(github.asked, []);
  const list = await store.list(app, true);
  assert.deepEqual(github.asked, ['https://api.github.com/repos/maker/package/releases?per_page=30']);
  assert.deepEqual(names(list), VERSIONS);
  assert.deepEqual(list.releases[0], { version: VERSIONS[0], published: '2026-12-14T10:00:00Z',
    notes: 'Notes of ' + VERSIONS[0], size: contents(VERSIONS[0]).length, downloaded: false });
  assert.deepEqual(names(await store.list(app)), VERSIONS);
  assert.equal(github.asked.length, 1);
});

test('skips drafts, foreign addresses, odd tags and files without a checksum', async t => {
  const { github, store } = await setup(t);
  github.answer = [release(VERSIONS[0]), release('2026.12.11', { draft: true }), release('2026.12.11', { tag_name: 'v../../x' }),
    release('2026.12.11', {}, { digest: null }), release('2026.12.11', {}, { size: 33 * 1024 * 1024 }),
    release('2026.12.11', {}, { browser_download_url: 'https://example.com/p.zip' }),
    release('2026.12.11', {}, { browser_download_url: 'https://github.com/other/package/releases/download/p.zip' }),
    release('2026.12.11', {}, { name: 'source.zip' }), { tag_name: 'v2026.12.11' }, null];
  assert.deepEqual(names(await store.list(app, true)), [VERSIONS[0]]);
  github.answer = [];
  const list = await store.list(app, true);
  assert.match(list.problem, /no usable release/);
  assert.deepEqual(names(list), [VERSIONS[0]]);
});

test('keeps the last list and the downloaded packages without the internet', async t => {
  const { github, store } = await setup(t);
  await store.list(app, true);
  const parts = [];
  assert.deepEqual((await store.load(app, VERSIONS[1], undefined, part => parts.push(part))).data, contents(VERSIONS[1]));
  assert.equal(parts.at(-1), 1);
  github.online = false;
  const list = await store.list(app, true);
  assert.match(list.problem, /DISCONNECTED/);
  assert.deepEqual(list.releases.map(({ downloaded }) => downloaded), [false, true, false]);
  assert.deepEqual((await store.load(app, VERSIONS[1])).data, contents(VERSIONS[1]));
  await assert.rejects(store.load(app, VERSIONS[0]), /Download failed: .*DISCONNECTED/);
  await assert.rejects(store.load(app, '2020.01.01'), /no longer listed/);
  github.online = true;
  github.status = 403;
  assert.equal((await store.list(app, true)).problem, 'GitHub answered 403');
});

test('a download that does not match the checksum is not kept, and a damaged copy is fetched again', async t => {
  const { folder, github, store } = await setup(t);
  await store.list(app, true);
  const { file } = github;
  github.file = url => Buffer.from(file(url)).fill(0);
  await assert.rejects(store.load(app, VERSIONS[0]), /Download damaged/);
  github.file = url => Buffer.concat([file(url), Buffer.from('more')]);
  await assert.rejects(store.load(app, VERSIONS[0]), /larger than announced/);
  assert.deepEqual((await fs.readdir(join(folder, app.id))).sort(), ['releases.json']);
  github.file = file;
  await store.load(app, VERSIONS[0]);
  const copy = join(folder, app.id, VERSIONS[0] + '.zip');
  await fs.writeFile(copy, 'damaged');
  assert.equal((await store.list(app)).releases[0].downloaded, false);
  assert.deepEqual((await store.load(app, VERSIONS[0])).data, contents(VERSIONS[0]));
  assert.deepEqual(await fs.readFile(copy), contents(VERSIONS[0]));
});

test('only the last few downloads stay on the PC', async t => {
  const { folder, github, store } = await setup(t);
  const versions = Array.from({ length: 7 }, (_, index) => `2026.12.0${index + 1}.${index + 1}-abcdef1`);
  github.answer = versions.map(version => release(version));
  await store.list(app, true);
  for (const [index, version] of versions.entries()) {
    await store.load(app, version);
    await fs.utimes(join(folder, app.id, version + '.zip'), index, index);
  }
  await store.load(app, versions[0]);
  const kept = (await fs.readdir(join(folder, app.id))).filter(name => name.endsWith('.zip')).sort();
  assert.deepEqual(kept, [versions[0], ...versions.slice(3)].map(version => version + '.zip'));
});

test('a download that is not a usable package of that version is not kept', async t => {
  const { folder, store } = await setup(t);
  await store.list(app, true);
  const refuse = () => { throw new Error('unreadable'); };
  await assert.rejects(store.load({ ...app, loadPackage: refuse }, VERSIONS[0]), /unreadable/);
  const other = () => ({ providers: VERSIONS[1] + '+CLEAN' });
  await assert.rejects(store.load({ ...app, loadPackage: other }, VERSIONS[0]), /Invalid package: .* was asked for/);
  assert.deepEqual(await fs.readdir(join(folder, app.id)), ['releases.json']);
});

test('a version kept on the PC stays listed after newer ones push it out', async t => {
  const { github, store } = await setup(t);
  await store.list(app, true);
  await store.load(app, VERSIONS[2]);
  github.answer = Array.from({ length: 10 }, (_, index) => release(`2026.12.${20 + index}`));
  const list = await store.list(app, true);
  assert.equal(list.releases.length, 11);
  assert.deepEqual(names(list).at(-1), VERSIONS[2]);
  github.online = false;
  assert.deepEqual((await store.load(app, VERSIONS[2])).data, contents(VERSIONS[2]));
});

test('a damaged saved list counts as no list', async t => {
  const { folder, store } = await setup(t);
  await store.list(app, true);
  for (const text of ['{', 'null', '{"releases":1}']) {
    await fs.writeFile(join(folder, app.id, 'releases.json'), text);
    assert.deepEqual(names(await store.list(app)), [], text);
  }
});
