// SPDX-License-Identifier: GPL-3.0-only
// one run of the app with a car that the tests can exchange
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { carStore, guardCar } = require('../node/known-car');

const MINE = 'WBAXX1234567890AB';
const OTHER = 'WBAYY7654321098CD';
const peer = { send: () => {} };

async function folder(t) {
  const path = await fs.mkdtemp(join(tmpdir(), 'known-car-'));
  t.after(() => fs.rm(path, { recursive: true, force: true }));
  return path;
}

// one run of the app; car.vin and car.key can change while it runs
function app(path, car, say = true) {
  const [questions, done, closed] = [[], [], []];
  const guard = guardCar({
    store: carStore(path),
    ask: async question => {
      questions.push(question);
      return typeof say === 'function' ? say() : say;
    },
    vinOf: async () => car.vin,
    connect: async ({ onHostKey }) => {
      onHostKey(car.key);
      return { linkAddress: '169.254.10.20', close: () => closed.push(car.key) };
    },
  });
  const channel = name => guard.wrap('installer:' + name, async args => {
    done.push(args?.operation ?? name);
    return { value: 'done' };
  });
  const calls = Object.fromEntries(['operate', 'restart', 'ssh-unlock', 'ssh-restore', 'connect']
    .map(name => [name, channel(name)]));
  return { closed, questions, done, connect: () => guard.connectHeadUnit({}, () => {}),
    call: (name, args) => calls[name](args, peer) };
}

module.exports = { MINE, OTHER, app, folder, peer };
