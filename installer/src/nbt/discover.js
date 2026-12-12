// SPDX-License-Identifier: GPL-3.0-only
// find a head unit's SSH server on the ENET link (169.254.0.0/16): the usual address first, then the PC's ARP table,
// then the whole subnet, ports 22 and 31
const { execFile } = require('node:child_process');
const net = require('node:net');
const os = require('node:os');

const { InstallError } = require('./errors');
const { DEFAULT_HOST } = require('./ssh');
const PORTS = [22, 31];
const PARALLEL_HOSTS = 512;
const CONNECT_MS = 600;
const BANNER_MS = 2500;

function isLinkLocal(address) {
  return /^169\.254\.\d{1,3}\.\d{1,3}$/.test(address);
}

function localAddresses(interfaces = os.networkInterfaces()) {
  return Object.values(interfaces).flat()
    .filter(entry => entry && entry.family === 'IPv4' && isLinkLocal(entry.address))
    .map(entry => entry.address);
}

function parseArp(text) {
  const hosts = [];
  for (const match of text.matchAll(/\b(169\.254\.\d{1,3}\.\d{1,3})\s+([0-9a-f]{2}[-:][0-9a-f-:]{14})/gi)) {
    const [, address, mac] = match;
    if (!/^ff[-:]ff/i.test(mac) && !address.endsWith('.255') && !hosts.includes(address)) hosts.push(address);
  }
  return hosts;
}

function arpNeighbours() {
  return new Promise(resolve => {
    execFile('arp', ['-a'], { timeout: 3000, windowsHide: true }, (error, stdout) => resolve(error ? [] : parseArp(stdout)));
  });
}

// connect, then wait for the "SSH-" line every SSH server sends first; resolves to the banner or null
function probe(host, port, signal) {
  return new Promise(resolve => {
    const socket = net.connect({ host, port });
    let banner = '';
    let timer = setTimeout(() => done(null), CONNECT_MS);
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
      timer = setTimeout(() => done(null), BANNER_MS);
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

async function findOn(hosts, total, { signal, onProgress, probeHost }) {
  let checked = 0;
  let found = null;
  const iterator = hosts[Symbol.iterator]();
  async function worker() {
    for (let next = iterator.next(); !next.done && !found && !signal?.aborted; next = iterator.next()) {
      const host = next.value;
      const results = await Promise.all(PORTS.map(port => probeHost(host, port, signal)));
      const index = results.findIndex(Boolean);
      if (index >= 0 && !found) found = { host, port: PORTS[index], banner: results[index] };
      checked += 1;
      if (checked % 64 === 0) onProgress?.({ checked, total });
    }
  }
  await Promise.all(Array.from({ length: PARALLEL_HOSTS }, worker));
  return found;
}

async function discover({ signal, onProgress, log = () => {}, probeHost = probe, neighbours = arpNeighbours,
  ownAddresses = localAddresses } = {}) {
  const own = ownAddresses();
  const quick = [DEFAULT_HOST, ...(await neighbours()).filter(host => host !== DEFAULT_HOST && !own.includes(host))];
  log('Searching ' + quick.join(', ') + ' on ports ' + PORTS.join(' and '));
  let found = await findOn(quick, quick.length, { signal, probeHost });
  if (found || signal?.aborted) return found;
  if (!own.length) throw new InstallError('No ENET link: this PC has no 169.254 address, so the subnet was not searched.');
  const skip = new Set([...quick, ...own]);
  const total = 254 * 254 - [...skip].filter(isLinkLocal).length;
  log('Searching all of 169.254.0.0/16 from ' + own.join(', '));
  found = await findOn(subnetHosts(skip), total, { signal, onProgress, probeHost });
  return found;
}

module.exports = { PORTS, discover, isLinkLocal, localAddresses, parseArp, probe, subnetHosts };
