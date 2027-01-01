// SPDX-License-Identifier: GPL-3.0-only
// asks before anything is done to a car that is not the one used last: a phone can join another car's adapter by itself
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { readVin } = require('#nbt/enet/unlock');
const { InstallError } = require('#nbt/errors');

const CONNECTED = ['installer:operate', 'installer:restart'];
const CHANGES = [...CONNECTED, 'installer:ssh-unlock', 'installer:ssh-restore'];
const READS = ['status', 'check-update', 'logs'];
const END = 7;
const SILENT = 'The car did not say which one it is. Nothing was sent. Check the head unit again.';
const REFUSED = 'Nothing was changed on this car. Connect the phone to your own car and try again.';
const CHANGED = 'The connection changed while the app asked. Nothing was changed. Try again.';
const UNCHECKED = 'The car could not be checked. Nothing was sent. Try again.';
const BUSY = 'Another operation is in progress.';
const isRead = args => READS.includes(args?.operation);

const sameCar = (a, b) => Boolean(a && b) && a.by === b.by && a.hash === b.hash;
const describe = (by, text) => ({ by, hash: createHash('sha256').update(text).digest('hex'),
  end: by === 'vin' ? text.slice(-END) : null });

async function identify(vinOf, { localAddress, key, log }) {
  log('Asking the car for its VIN ...');
  const vin = await vinOf({ localAddress, log }).catch(() => null);
  if (vin) return describe('vin', vin);
  return key ? describe('key', key) : null;
}

// the phone can change networks after the answer, so the car is read again on the connection that will change it
async function confirmed(client, car) {
  try {
    if (!sameCar(describe('vin', await readVin(client)), car)) throw new InstallError(REFUSED);
    return client;
  } catch (error) {
    client.close();
    throw error;
  }
}

function carStore(folder) {
  const file = join(folder, 'last-car.json');
  return {
    async read() {
      try {
        return JSON.parse(await fs.readFile(file, 'utf8'));
      } catch (error) {
        if (error.code === 'ENOENT' || error instanceof SyntaxError) return null;
        throw error;
      }
    },
    async write(car) {
      await fs.mkdir(folder, { recursive: true });
      await fs.writeFile(file + '.tmp', JSON.stringify(car) + '\n', { mode: 0o600 });
      await fs.rename(file + '.tmp', file);
    },
  };
}

// the reason why a change may not go on, or null; a second change does not wait behind an open question
function oneAtATime(problem) {
  let asking = false;
  return async (...args) => {
    if (asking) return BUSY;
    asking = true;
    try {
      return await problem(...args);
    } catch (error) {
      return error?.message || UNCHECKED;
    } finally {
      asking = false;
    }
  };
}

// ask({ vinEnd, before }): vinEnd is null for a car known only by its SSH key, before is null for the first car
// transport(ip, link) opens the diagnostic connection for the actions that bound() wraps
function guardCar({ store, ask, vinOf, connect, transport }) {
  let session = null;
  let approved = null;

  // the Manager finishes an open removal and runs its detection as soon as it has the connection
  async function connectHeadUnit(options, log, lost) {
    let key;
    const remote = await connect({ ...options, onHostKey: hash => { key = hash; } }, log, lost);
    session = { key, link: remote.linkAddress ?? options.localAddress, car: null };
    const error = await problem(true, options, log);
    if (error === null) return remote;
    remote.close();
    throw new InstallError(error);
  }

  const bound = action => options => action({ ...options,
    connectTransport: async (ip, link) => confirmed(await transport(ip, link), approved) });

  const problem = oneAtATime(async (connected, args, log) => {
    const here = connected ? session : null;
    const car = here?.car ?? await identify(vinOf,
      { localAddress: here ? here.link : args?.localAddress, key: here?.key, log });
    if (!car) return SILENT;
    if (here) here.car = car;
    if (!sameCar(car, approved)) {
      const last = await store.read();
      if (!sameCar(car, last)) {
        if (!await ask({ vinEnd: car.end, before: last?.end ?? null })) return REFUSED;
        if (connected && here !== session) return CHANGED;
        await store.write(car);
      }
      approved = car;
    }
    return connected && here !== session ? CHANGED : null;
  });

  function wrap(channel, listener) {
    if (!CHANGES.includes(channel)) return listener;
    const connected = CONNECTED.includes(channel);
    return async (args, peer) => {
      if (connected && !session || isRead(args)) return listener(args, peer);
      const error = await problem(connected, args, line => peer.send('installer:log', line));
      return error === null ? listener(args, peer) : { error };
    };
  }
  return { bound, connectHeadUnit, wrap };
}

module.exports = { carStore, guardCar };
