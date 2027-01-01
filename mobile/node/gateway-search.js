// SPDX-License-Identifier: GPL-3.0-only
// find the gateway by asking single addresses: iOS allows a broadcast only to apps that Apple approved for it
const dgram = require('node:dgram');
const { setTimeout: delay } = require('node:timers/promises');
const { encode, CONTROL, HEADER } = require('#nbt/enet/frame');

const IDENT_PORT = 6811;
const GATEWAY = '10';
const REPEAT_MS = 500;
const TICK_MS = 20;
const REQUEST = encode(CONTROL.identification, Buffer.alloc(0));

function parseIdentification(message) {
  if (message.length < HEADER || message.readUInt16BE(4) !== CONTROL.identification) return null;
  if (message.readUInt32BE(0) !== message.length - HEADER) return null;
  const text = message.subarray(HEADER).toString('latin1');
  const diagadr = /DIAGADR([0-9A-F]{2})/i.exec(text)?.[1];
  return diagadr ? { diagadr, vin: /BMWVIN([A-HJ-NPR-Z0-9]{17})/.exec(text)?.[1] ?? null } : null;
}

async function openSocket(create, localAddress) {
  const socket = create('udp4');
  await new Promise((resolve, reject) => {
    socket.once('error', reject);
    socket.bind({ port: 0, ...(localAddress ? { address: localAddress } : {}) }, () => {
      socket.off('error', reject);
      resolve();
    });
  });
  return socket;
}

// asks again while it waits: the first packet to a new address is easily lost
async function identifyDirect(ip, { localAddress, port = IDENT_PORT, timeout = 2000,
  create = dgram.createSocket } = {}) {
  const socket = await openSocket(create, localAddress);
  const { promise, resolve, reject } = Promise.withResolvers();
  let left = false;
  let failure = null;
  const ask = () => socket.send(REQUEST, port, ip, error => {
    if (error) failure = error;
    else left = true;
  });
  socket.on('error', error => { failure = error; });
  socket.on('message', (message, from) => {
    const reply = from.address === ip ? parseIdentification(message) : null;
    if (reply) resolve({ ip, ...reply });
  });
  const repeat = setInterval(ask, REPEAT_MS);
  const deadline = setTimeout(() => (failure && !left ? reject(failure) : resolve(null)), timeout);
  ask();
  try {
    return await promise;
  } finally {
    clearInterval(repeat);
    clearTimeout(deadline);
    socket.close();
  }
}

// one datagram, to learn whether the phone lets the app send at all; gives the error's code or null
async function touch(ip, localAddress, { port = IDENT_PORT, create = dgram.createSocket } = {}) {
  const socket = await openSocket(create, localAddress);
  try {
    return await new Promise(resolve => socket.send(REQUEST, port, ip, error => resolve(error?.code ?? null)));
  } finally {
    socket.close();
  }
}

const usable = host => !/\.(0|255)$/.test(host);

// runs to its end after an answer too, or a second gateway would go unseen
async function sweep({ hosts, localAddress, port = IDENT_PORT, perSecond = 2000, settle = 2000, onProgress, signal,
  create = dgram.createSocket }) {
  const started = Date.now();
  const socket = await openSocket(create, localAddress);
  const gateways = new Set();
  const sendErrors = {};
  let sent = 0;
  let asked = 0;
  const count = error => { sendErrors[error.code ?? 'unknown'] = (sendErrors[error.code ?? 'unknown'] ?? 0) + 1; };
  socket.on('error', count);
  socket.on('message', (message, from) => {
    if (parseIdentification(message)?.diagadr === GATEWAY) gateways.add(from.address);
  });
  for (const host of hosts) {
    if (!usable(host)) continue;
    while (!signal?.aborted && asked >= ((Date.now() - started + TICK_MS) * perSecond) / 1000) {
      onProgress?.({ asked, sent });
      await delay(TICK_MS);
    }
    if (signal?.aborted) break;
    asked += 1;
    socket.send(REQUEST, port, host, error => (error ? count(error) : sent += 1));
  }
  await delay(settle, null, { signal }).catch(() => {});
  socket.close();
  const found = [...gateways].sort();
  return { gateway: found.length === 1 ? found[0] : null, ambiguous: found.length > 1 ? found : [], sent, sendErrors,
    ms: Date.now() - started };
}

module.exports = { parseIdentification, identifyDirect, sweep, touch };
