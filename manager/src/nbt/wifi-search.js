// SPDX-License-Identifier: GPL-3.0-only
// find the SSH server that the phone package runs on port 8000, for a PC that reaches the head unit over Wi-Fi: the
// car's own network, or an ENET adapter with a Wi-Fi of its own; only the /24 network of an adapter is asked
const { listAdapters, probe } = require('./discover');

const CAR = '192.168.105.1';
const PORT = 8000;
const PARALLEL = 64;
// the server waits 2 s for a client that says nothing, so the probe greets it first
const GREETING = { hello: 'SSH-2.0-myNBT\r\n', connectMs: 1000, answerMs: 4000 };
const PRIVATE = /^(10|192\.168|172\.(1[6-9]|2\d|3[01]))\./;
const CONTAINER = /^(docker|br-|veth|virbr)/;

const network = address => address.slice(0, address.lastIndexOf('.') + 1);
const greet = (host, port, signal, localAddress) => probe(host, port, signal, localAddress, GREETING);

function usable(adapters, localAddress) {
  return adapters.filter(({ name, address, virtual }) => PRIVATE.test(address) &&
    (localAddress ? address === localAddress : !virtual && !CONTAINER.test(name)));
}

// the last login's address and the car's usual one, as far as they are on this adapter's network
function likely(address, last) {
  const known = [{ host: CAR, port: PORT }];
  if (last && !(last.host === CAR && last.port === PORT)) known.unshift({ host: last.host, port: last.port });
  return known.filter(({ host }) => network(host) === network(address) && host !== address);
}

function others(address) {
  return Array.from({ length: 254 }, (_, index) => ({ host: network(address) + (index + 1), port: PORT }))
    .filter(({ host }) => host !== address);
}

async function firstAnswer(targets, localAddress, { probeHost, signal }) {
  const waiting = [...targets];
  let found = null;
  async function worker() {
    while (waiting.length && !found && !signal?.aborted) {
      const { host, port } = waiting.shift();
      const banner = await probeHost(host, port, signal, localAddress);
      if (banner && !found) found = { host, port, banner, localAddress };
    }
  }
  await Promise.all(Array.from({ length: PARALLEL }, worker));
  return found;
}

// undefined when no adapter is on such a network, null when nothing answered
async function findOverWifi({ signal, log = () => {}, localAddress, last, adapters = listAdapters(),
  probeHost = greet } = {}) {
  const links = usable(adapters, localAddress);
  if (!links.length) return undefined;
  for (const targets of [address => likely(address, last), others]) {
    for (const { address } of links) {
      const asked = targets(address);
      if (!asked.length) continue;
      log(`Searching ${asked.length === 1 ? asked[0].host : asked.length + ' addresses'} from ${address} for SSH ...`);
      const found = await firstAnswer(asked, address, { probeHost, signal });
      if (found || signal?.aborted) return found;
    }
  }
  return null;
}

module.exports = { findOverWifi };
