// SPDX-License-Identifier: GPL-3.0-only
// find a head unit's SSH server on the ENET link (169.254.0.0/16): for each chosen network adapter, the usual address
// first, then that adapter's ARP neighbours, then the whole subnet, ports 22 and 31; every connection leaves through the
// adapter it belongs to, so a PC with several adapters never probes the wrong network
const { execFile } = require('node:child_process');
const net = require('node:net');
const os = require('node:os');
const { InstallError } = require('./errors');
const { DEFAULT_HOST } = require('./ssh');

const PORTS = [22, 31];
const PARALLEL_HOSTS = 512;
const CONNECT_MS = 600;
const BANNER_MS = 2500;
const VIRTUAL = /vEthernet|WSL|Hyper-V|VirtualBox|VMware|Loopback|Bluetooth|TAP|Tailscale|ZeroTier|WireGuard/i;

function isLinkLocal(address) {
  return /^169\.254\.\d{1,3}\.\d{1,3}$/.test(address);
}

// every IPv4 network adapter of the PC, adapters on the ENET link first, virtual ones last
function listAdapters(interfaces = os.networkInterfaces()) {
  const adapters = [];
  for (const [name, entries] of Object.entries(interfaces)) {
    for (const entry of entries ?? []) {
      if (entry.family !== 'IPv4' || entry.internal) continue;
      adapters.push({ name, address: entry.address, linkLocal: isLinkLocal(entry.address), virtual: VIRTUAL.test(name) });
    }
  }
  const rank = adapter => (adapter.linkLocal ? 0 : 2) + (adapter.virtual ? 1 : 0);
  return adapters.sort((a, b) => rank(a) - rank(b) || a.name.localeCompare(b.name));
}

function localAddresses(interfaces) {
  return listAdapters(interfaces).filter(adapter => adapter.linkLocal).map(adapter => adapter.address);
}

const UNIX_ARP = /^\S+ \((169\.254\.\d{1,3}\.\d{1,3})\) at ([0-9a-f]{1,2}(?::[0-9a-f]{1,2}){5})\b.*?\bon (\S+)/i;

// the names of the network interfaces that hold this address (macOS and Linux name the interface in "arp -a")
function interfaceNames(address, interfaces) {
  return Object.entries(interfaces).filter(([, entries]) => (entries ?? []).some(entry => entry.address === address))
    .map(([name]) => name);
}

// 169.254 neighbours from "arp -a"; with an adapter address, only the section of that adapter.
// Windows lists them in a section per adapter address; macOS and Linux write one line per neighbour with the
// interface name ("? (169.254.199.99) at 0:1a:2b:3c:4d:5e on en7 [ethernet]"), and macOS drops leading zeros.
function parseArp(text, adapter, interfaces = os.networkInterfaces()) {
  const hosts = [];
  const names = adapter ? interfaceNames(adapter, interfaces) : null;
  const add = (address, mac) => {
    if (!/^ff[-:]ff/i.test(mac) && !address.endsWith('.255') && !hosts.includes(address)) hosts.push(address);
  };
  let section = null;
  for (const line of text.split(/\r?\n/)) {
    const unix = line.match(UNIX_ARP);
    if (unix) {
      if (!names || names.includes(unix[3])) add(unix[1], unix[2]);
      continue;
    }
    if (/^\S+ \(\d{1,3}(?:\.\d{1,3}){3}\) at /.test(line)) continue;
    const header = line.match(/^\S.*?(\d{1,3}(?:\.\d{1,3}){3})/);
    if (header) {
      section = header[1];
      continue;
    }
    const match = line.match(/^\s+(169\.254\.\d{1,3}\.\d{1,3})\s+([0-9a-f]{2}(?:[-:][0-9a-f]{2}){5})/i);
    if (!match || (adapter && section !== adapter)) continue;
    add(match[1], match[2]);
  }
  return hosts;
}

function arpNeighbours(adapter, { platform = process.platform, run = execFile } = {}) {
  return new Promise(resolve => {
    // without -n macOS looks up each name, and for a 169.254 address that takes longer than the timeout
    run('arp', [platform === 'darwin' ? '-an' : '-a'], { timeout: 3000, windowsHide: true },
      (error, stdout) => resolve(error ? [] : parseArp(stdout, adapter)));
  });
}

// connect from the given adapter address, then wait for the "SSH-" line every SSH server sends; hello: said before it
function probe(host, port, signal, localAddress, { hello, connectMs = CONNECT_MS, answerMs = BANNER_MS } = {}) {
  return new Promise(resolve => {
    const socket = net.connect({ host, port, ...(localAddress ? { localAddress } : {}) });
    let banner = '';
    let timer = setTimeout(() => done(null), connectMs);
    const done = result => {
      clearTimeout(timer);
      signal?.removeEventListener('abort', abort);
      socket.destroy();
      resolve(result);
    };
    const abort = () => done(null);
    signal?.addEventListener('abort', abort);
    socket.once('connect', () => {
      clearTimeout(timer);
      timer = setTimeout(() => done(null), answerMs);
      if (hello) socket.write(hello);
    });
    socket.on('data', chunk => {
      banner += chunk.toString('latin1');
      const line = banner.split(/\r?\n/)[0];
      if (banner.includes('\n') || banner.length > 255) done(line.startsWith('SSH-') ? line.trim() : null);
    });
    socket.once('error', () => done(null));
    socket.once('close', () => done(null));
  });
}

// every usable 169.254.x.y host (x from 1 to 254), the 169.254.199.x block first (where NBT units usually sit)
function* subnetHosts(skip) {
  const thirds = [199, ...Array.from({ length: 254 }, (_, index) => index + 1).filter(third => third !== 199)];
  for (const third of thirds) {
    for (let fourth = 1; fourth < 255; fourth += 1) {
      const host = '169.254.' + third + '.' + fourth;
      if (!skip.has(host)) yield host;
    }
  }
}

async function findOn(hosts, localAddress, { signal, onProgress, probeHost, done = 0, total }) {
  let checked = 0;
  let found = null;
  const iterator = hosts[Symbol.iterator]();
  async function worker() {
    for (let next = iterator.next(); !next.done && !found && !signal?.aborted; next = iterator.next()) {
      const host = next.value;
      const results = await Promise.all(PORTS.map(port => probeHost(host, port, signal, localAddress)));
      const index = results.findIndex(Boolean);
      if (index >= 0 && !found) found = { host, port: PORTS[index], banner: results[index], localAddress };
      checked += 1;
      if (onProgress && checked % 64 === 0) onProgress({ checked: done + checked, total });
    }
  }
  await Promise.all(Array.from({ length: PARALLEL_HOSTS }, worker));
  return found;
}

// localAddress: search only from that adapter; without it, from every adapter on the ENET link in turn
async function discover({ signal, onProgress, log = () => {}, localAddress, probeHost = probe, neighbours = arpNeighbours,
  ownAddresses = localAddresses } = {}) {
  if (localAddress && !isLinkLocal(localAddress)) {
    throw new InstallError('No ENET link: the adapter ' + localAddress + ' has no 169.254 address.');
  }
  const all = ownAddresses();
  const adapters = localAddress ? [localAddress] : all;
  if (!adapters.length) throw new InstallError('No ENET link: this PC has no 169.254 address, so the subnet was not searched.');

  for (const adapter of adapters) {
    const quick = [DEFAULT_HOST, ...(await neighbours(adapter)).filter(host => host !== DEFAULT_HOST && !all.includes(host))];
    log('Searching ' + quick.join(', ') + ' from ' + adapter + ' on ports ' + PORTS.join(' and '));
    const found = await findOn(quick, adapter, { signal, probeHost });
    if (found || signal?.aborted) return found;
  }
  const subnet = 254 * 254;
  for (const [index, adapter] of adapters.entries()) {
    const skip = new Set([DEFAULT_HOST, ...all]);
    log('Searching all of 169.254.0.0/16 from ' + adapter);
    const found = await findOn(subnetHosts(skip), adapter,
      { signal, onProgress, probeHost, done: index * subnet, total: adapters.length * subnet });
    if (found || signal?.aborted) return found;
  }
  return null;
}

module.exports = {
  PORTS, arpNeighbours, discover, isLinkLocal, listAdapters, localAddresses, parseArp, probe, subnetHosts,
};
