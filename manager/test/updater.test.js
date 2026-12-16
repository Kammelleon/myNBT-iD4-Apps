// SPDX-License-Identifier: GPL-3.0-only
// which Manager release is offered, and what is kept of its download, against a pretend GitHub
const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { ManagerUpdater } = require('#main/updater');

const API = 'https://api.github.com/repos/Kammelleon/myNBT-iD4-Apps/releases/latest';
const FILES = 'https://github.com/Kammelleon/myNBT-iD4-Apps/releases/download/';
const NEW = Buffer.from('new Manager');

function release(version, changes = {}, file = {}) {
  return { tag_name: 'v' + version, draft: false, prerelease: false, body: 'Notes of ' + version, ...changes,
    assets: [
    { name: 'SHA256SUMS.txt', size: 1, digest: 'sha256:' + '0'.repeat(64), browser_download_url: FILES + 'x' },
    { name: `myNBT-Apps-Manager-${version}.exe`, size: NEW.length,
      browser_download_url: FILES + 'v' + version + '/m.exe',
      digest: 'sha256:' + createHash('sha256').update(NEW).digest('hex'), ...file }] };
}

async function setup(t) {
  const place = await fs.mkdtemp(join(__dirname, 'updater-'));
  t.after(() => fs.rm(place, { force: true, recursive: true }));
  const [exe, folder] = [join(place, 'Manager.exe'), join(place, 'update')];
  await fs.writeFile(exe, 'old Manager');
  const github = { answer: release('1.2.0'), file: NEW, asked: [] };
  async function fetch(url) {
    github.asked.push(url);
    return url === API ? Response.json(github.answer, { status: github.status ?? 200 }) : new Response(github.file);
  }
  const open = (version = '1.1.1', more = {}) => new ManagerUpdater({ version, exe, folder, fetch,
    takeLock: async () => {}, ...more });
  return { place, exe, folder, github, open };
}

test('offers only a newer, finished release whose file can be checked', async t => {
  const { github, open } = await setup(t);
  assert.deepEqual(await open().check(), { version: '1.2.0', notes: 'Notes of 1.2.0', ready: false });
  assert.deepEqual(github.asked, [API]);
  for (const [running, published, offered] of [['1.1.1', '1.1.1', false], ['1.1.1', '1.1.0', false],
    ['1.10.0', '1.9.9', false], ['1.9.9', '1.10.0', true], ['1.1.9', '2.0.0', true], ['2.0.0', '1.9.9', false]]) {
    github.answer = release(published);
    assert.equal(Boolean(await open(running).check()), offered, running + ' to ' + published);
  }
  for (const answer of [release('1.2.0', { draft: true }), release('1.2.0', { prerelease: true }),
    release('1.2.0', { tag_name: 'v../x' }), release('1.2.0', { tag_name: 'v2026.12.16.4-abcdef12' }),
    release('1.2.0', {}, { digest: null }), release('1.2.0', {}, { size: 0 }),
    release('1.2.0', {}, { name: 'other.exe' }),
    release('1.2.0', {}, { browser_download_url: 'https://example.com/m.exe' }), {}, null]) {
    github.answer = answer;
    assert.equal(await open().check(), null);
  }
  github.answer = release('1.2.0', {}, { name: 'myNBT-Apps-Manager.exe' });
  assert.equal((await open().check()).version, '1.2.0');
  github.status = 403;
  await assert.rejects(open().check(), /GitHub answered 403/);
});

test('a finished download is ready at the next start and is not fetched again', async t => {
  const { exe, folder, github, open } = await setup(t);
  const updater = open();
  await assert.rejects(updater.download(() => {}), /No newer version/);
  await updater.check();
  const parts = [];
  await updater.download(part => parts.push(part));
  assert.equal(parts.at(-1), 1);
  assert.deepEqual(await fs.readdir(folder), ['1.2.0.exe']);
  const next = open();
  assert.equal((await next.check()).ready, true);
  const asked = github.asked.length;
  await next.download(() => {});
  assert.equal(github.asked.length, asked);
  assert.equal(await fs.readFile(exe, 'utf8'), 'old Manager');
});

test('a partial or damaged download is deleted and never started', async t => {
  const { folder, github, open } = await setup(t);
  const updater = open('1.1.1', { start: assert.fail });
  await updater.check();
  for (const [file, message] of [[NEW.subarray(0, 4), /failed: it ended early/], [Buffer.alloc(NEW.length), /damaged/],
    [Buffer.concat([NEW, NEW]), /failed: larger than announced/]]) {
    github.file = file;
    await assert.rejects(updater.download(() => {}), message);
    assert.deepEqual(await fs.readdir(folder), []);
    await assert.rejects(updater.restart(), /missing or damaged/);
  }
  github.file = NEW;
  await updater.download(() => {});
  await fs.writeFile(join(folder, '1.2.0.exe'), 'changed');
  await assert.rejects(updater.restart(), /missing or damaged/);
  assert.deepEqual(await fs.readdir(folder), []);
});

test('a folder that cannot be written is reported before anything is downloaded', async t => {
  const { place, github, open } = await setup(t);
  const updater = open('1.1.1', { exe: join(place, 'missing', 'Manager.exe') });
  await updater.check();
  await assert.rejects(updater.download(() => {}), /doesn't let the Manager change files in its folder/);
  assert.deepEqual(github.asked, [API]);
});

test('a start clears what earlier updates left and keeps a later version', async t => {
  const { place, exe, folder, open } = await setup(t);
  await fs.mkdir(folder);
  for (const name of ['1.1.0.exe', '1.1.1.exe', '1.2.0.exe', '1.2.0.exe.part']) {
    await fs.writeFile(join(folder, name), '');
  }
  await fs.writeFile(exe + '.mynbt-update', 'half');
  await fs.writeFile(exe + '.part', 'a browser download');
  assert.equal(await open().finish(), false);
  assert.deepEqual(await fs.readdir(folder), ['1.2.0.exe']);
  assert.deepEqual((await fs.readdir(place)).sort(), ['Manager.exe', 'Manager.exe.part', 'update']);
});

test('a reloaded window starts no second download and no second swap', async t => {
  const { exe, folder, github, open } = await setup(t);
  const updater = open();
  await updater.check();
  await Promise.all([updater.download(() => {}), updater.download(() => {})]);
  assert.equal(github.asked.filter(url => url !== API).length, 1);
  await fs.writeFile(exe + '.mynbt-update', NEW);
  const next = open('1.2.0', { replaces: true });
  assert.deepEqual([await next.finish(), await next.finish()], [true, true]);
  assert.deepEqual(await fs.readFile(exe), NEW);
  assert.deepEqual(await fs.readdir(folder), ['started']);
});
