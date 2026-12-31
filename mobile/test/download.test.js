// SPDX-License-Identifier: GPL-3.0-only
// a download by the phone looks to the Manager like the answer of a fetch
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { askGitHub, receive } = require('#main/github');
const { createFetch } = require('../node/download');

const FILE = 'https://github.com/owner/project/releases/download/v1/package.zip';

// the phone's side: headers first, then the file grows, then the end is reported
async function phone(t, { chunks = [], status = 200, refuse, failure, hold } = {}) {
  const folder = await fs.mkdtemp(join(tmpdir(), 'phone-download-'));
  t.after(() => fs.rm(folder, { recursive: true, force: true }));
  const calls = [];
  const end = Promise.withResolvers();
  let cancelled = false;
  const native = async (name, args) => {
    calls.push([name, args]);
    if (name === 'cancelDownload') {
      cancelled = true;
      return end.reject(new Error('cancelled'));
    }
    if (name === 'downloadEnd') return end.promise;
    if (refuse) throw new Error(refuse);
    (async () => {
      for (const chunk of chunks) {
        await new Promise(done => setTimeout(done, 20));
        if (cancelled) return;
        await fs.appendFile(args.path, chunk);
      }
      if (hold) return;
      if (failure) end.reject(new Error(failure));
      else end.resolve({});
    })();
    return { status };
  };
  end.promise.catch(() => {});
  return { fetch: createFetch({ native, folder }), calls, folder };
}

test('the Manager receives a file piece by piece and complete', async t => {
  const chunks = ['one ', 'two ', 'three'].map(text => Buffer.from(text));
  const { fetch, folder } = await phone(t, { chunks });
  const got = [];
  const parts = [];
  await receive(fetch, { url: FILE, size: 13 }, (chunk, part) => { got.push(chunk); parts.push(part); });
  assert.equal(Buffer.concat(got).toString(), 'one two three');
  assert.equal(parts.at(-1), 1);
  assert.deepEqual(parts, [...parts].sort((a, b) => a - b));
  assert.deepEqual(await fs.readdir(folder), []);
});

test('the list of versions is read as JSON, with the headers the Manager sent', async t => {
  const { fetch, calls } = await phone(t, { chunks: [Buffer.from('[{"tag_'), Buffer.from('name":"v1"}]')] });
  assert.deepEqual(await askGitHub(fetch, 'owner/project/releases'), [{ tag_name: 'v1' }]);
  assert.deepEqual(calls[0][1].headers, { accept: 'application/vnd.github+json' });
});

test('an answer that is no success reaches the Manager and leaves no file', async t => {
  const { fetch, folder } = await phone(t, { status: 404, chunks: [Buffer.from('{}')] });
  await assert.rejects(askGitHub(fetch, 'owner/project/releases'), /GitHub answered 404/);
  await new Promise(done => setTimeout(done, 60));
  assert.deepEqual(await fs.readdir(folder), []);
});

test('other addresses are refused before the phone is asked', async t => {
  const { fetch, calls } = await phone(t);
  for (const url of ['http://github.com/a', 'https://example.com/a', 'https://github.com.example.com/a',
    'https://github.com:8443/a', 'https://user@github.com/a', 'file:///etc/passwd']) {
    await assert.rejects(fetch(url), /Only GitHub/, url);
  }
  assert.deepEqual(calls, []);
});

test('without internet the reason names the adapter', async t => {
  const { fetch } = await phone(t, { refuse: 'offline' });
  await assert.rejects(fetch(FILE), /GitHub cannot be reached\. The Wi-Fi of an ENET adapter has no internet\./);
  const later = await phone(t, { chunks: [Buffer.from('half')], failure: 'offline' });
  await assert.rejects(receive(later.fetch, { url: FILE, size: 8 }, () => {}), /GitHub cannot be reached/);
});

test('a refused redirect and a broken transfer are errors', async t => {
  const redirect = await phone(t, { refuse: 'The download was sent to another host.' });
  await assert.rejects(redirect.fetch(FILE), /another host/);
  const broken = await phone(t, { chunks: [Buffer.from('half')], failure: 'The connection was lost.' });
  await assert.rejects(receive(broken.fetch, { url: FILE, size: 8 }, () => {}), /connection was lost/);
  assert.deepEqual(await fs.readdir(broken.folder), []);
});

test('the signal stops the phone and ends the body with its reason', async t => {
  const { fetch, calls, folder } = await phone(t, { chunks: [Buffer.from('some')], hold: true });
  const stop = new AbortController();
  const response = await fetch(FILE, { signal: stop.signal });
  await assert.rejects(async () => {
    for await (const _chunk of response.body) stop.abort(new Error('no data for 30 seconds'));
  }, /no data for 30 seconds/);
  assert.ok(calls.some(([name]) => name === 'cancelDownload'));
  assert.deepEqual(await fs.readdir(folder), []);
});
