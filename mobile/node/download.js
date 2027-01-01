// SPDX-License-Identifier: GPL-3.0-only
// a fetch for GitHub that the phone's system carries out: it writes a file, which is read here while it grows
const { randomUUID } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');

const HOSTS = new Set(['api.github.com', 'github.com']);
const LOOK_MS = 50;
const PIECE = 256 * 1024;
const OFFLINE = 'GitHub cannot be reached. The Wi-Fi of an ENET adapter has no internet.';

const explained = error => error.message === 'offline' ? new Error(OFFLINE) : error;

function checked(address) {
  const url = new URL(address);
  if (url.protocol !== 'https:' || !HOSTS.has(url.hostname) || url.port || url.username || url.password) {
    throw new Error('Only GitHub is allowed for downloads.');
  }
  return url.href;
}

async function* growing(path, state, signal) {
  const file = await fs.open(path, 'r');
  try {
    for (let position = 0; ;) {
      signal?.throwIfAborted();
      const { ended } = state;
      const { bytesRead, buffer } = await file.read(Buffer.alloc(PIECE), 0, PIECE, position);
      position += bytesRead;
      if (bytesRead) yield buffer.subarray(0, bytesRead);
      else if (state.failure) throw state.failure;
      else if (ended) return;
      else await delay(LOOK_MS);
    }
  } finally {
    await file.close();
  }
}

function createFetch({ native, folder }) {
  return async function phoneFetch(address, { headers = {}, signal } = {}) {
    const url = checked(address);
    signal?.throwIfAborted();
    await fs.mkdir(folder, { recursive: true });
    const id = randomUUID();
    const path = join(folder, id);
    await fs.writeFile(path, '');
    const state = { ended: false, failure: null };
    const cancel = () => native('cancelDownload', { id }).catch(() => {});
    const clean = async () => {
      signal?.removeEventListener('abort', cancel);
      if (!state.ended) await cancel();
      await fs.rm(path, { force: true });
    };
    signal?.addEventListener('abort', cancel, { once: true });
    let status;
    try {
      ({ status } = await native('download', { id, url, path, headers }));
      signal?.throwIfAborted();
    } catch (error) {
      await clean();
      throw explained(error);
    }
    const finished = native('downloadEnd', { id })
      .catch(error => { state.failure = explained(error); }).then(() => { state.ended = true; });
    async function* body() {
      try {
        yield* growing(path, state, signal);
      } finally {
        await clean();
      }
    }
    const ok = status >= 200 && status < 300;
    if (!ok) await Promise.all([cancel(), finished]).then(clean);
    return { ok, status, body: body(), json: async () => JSON.parse(Buffer.concat(await Array.fromAsync(body()))) };
  };
}

module.exports = { createFetch };
