// SPDX-License-Identifier: GPL-3.0-only
// asks the phone's system for what Node cannot do; the page passes requests and answers on
const { randomUUID } = require('node:crypto');
const { rmSync } = require('node:fs');
const fs = require('node:fs/promises');
const { join } = require('node:path');

function createNative({ post, folder }) {
  const waiting = new Map();
  // an app that was ended leaves its question with the full VIN, and unfinished downloads
  rmSync(folder, { recursive: true, force: true });

  function ask(name, args = {}) {
    const id = randomUUID();
    return new Promise((resolve, reject) => {
      waiting.set(id, { resolve, reject });
      post({ kind: 'native', id, name, args });
    });
  }

  function answer({ id, value, error }) {
    const request = waiting.get(id);
    waiting.delete(id);
    if (error) request?.reject(new Error(error));
    else request?.resolve(value);
  }

  // question and answer go through a file: the page passes messages on, but it cannot write a yes
  async function confirmForceClose(details) {
    await fs.mkdir(folder, { recursive: true });
    const path = join(folder, randomUUID() + '.json');
    try {
      await fs.writeFile(path, JSON.stringify(details), { mode: 0o600 });
      await ask('confirmForceClose', { path });
      return JSON.parse(await fs.readFile(path, 'utf8')).confirmed === true;
    } catch {
      return false;
    } finally {
      await fs.rm(path, { force: true });
    }
  }
  return { ask, answer, confirmForceClose };
}

module.exports = { createNative };
