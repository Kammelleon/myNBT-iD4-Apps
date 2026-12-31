// SPDX-License-Identifier: GPL-3.0-only
// starts the phone app in a preview with a simulated car, and talks to it as its page does
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { fakePayload } = require('#tools/fake-payload');
const { startPreview } = require('../preview/server');

const LOGIN = { host: '169.254.199.99', port: 22, user: 'root', password: '', builtInPassword: true };

// the gateway's port is fixed only for a restart, so other tests take a free one and can run at the same time
async function start(t, car) {
  const folder = await fs.mkdtemp(join(tmpdir(), 'preview-'));
  await fakePayload(join(folder, 'payload/boost-and-torque'));
  const preview = await startPreview({ folder, port: 0, payload: join(folder, 'payload'), car });
  t.after(async () => {
    await preview.close();
    await fs.rm(folder, { recursive: true, force: true });
  });
  return { preview, base: 'http://127.0.0.1:' + preview.port };
}

// yes: what the person answers when the app asks about the car
async function page(t, base, yes = true) {
  const stop = new AbortController();
  t.after(() => stop.abort());
  const { body } = await fetch(base + '/events', { signal: stop.signal });
  const waiting = new Map();
  (async () => {
    let text = '';
    for await (const chunk of body.pipeThrough(new TextDecoderStream())) {
      const parts = (text + chunk).split('\n\n');
      text = parts.pop();
      for (const part of parts.filter(part => part.startsWith('data: '))) {
        const message = JSON.parse(part.slice(6));
        if (message.name === 'phone:car') send('phone:car-answer', { id: message.data.id, yes });
        else waiting.get(message.id)?.(message);
      }
    }
  })().catch(() => {});
  let id = 0;
  async function send(channel, args) {
    const answer = Promise.withResolvers();
    waiting.set(id += 1, answer.resolve);
    await fetch(base + '/call', { method: 'POST', body: JSON.stringify({ id, channel, args }) });
    const { value, error } = await answer.promise;
    if (error) throw new Error(error);
    return value;
  }
  const manager = (name, args) => send('installer:' + name, args);
  return Object.assign(manager, { phone: (name, args) => send('phone:' + name, args) });
}

module.exports = { LOGIN, page, start };
