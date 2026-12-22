// SPDX-License-Identifier: GPL-3.0-only
// Find the gateway (ZGW) with an HSFZ identification broadcast on UDP 6811. Every local IPv4 adapter
// gets its own socket and its own subnet broadcast, so an ENET adapter on 169.254.x.x is never missed.
const dgram = require('node:dgram');
const os = require('node:os');
const { InstallError } = require('../errors');
const { encode, CONTROL, HEADER } = require('./frame');

const IDENT_PORT = 6811;
const REQUEST = encode(CONTROL.identification, Buffer.alloc(0));

function broadcastOf(address, netmask) {
  const ip = address.split('.').map(Number);
  const mask = netmask.split('.').map(Number);
  if (ip.length !== 4 || mask.length !== 4) return null;
  return ip.map((part, i) => (part & mask[i]) | (~mask[i] & 0xff)).join('.');
}

function adapters(interfaces = os.networkInterfaces()) {
  const found = [];
  for (const list of Object.values(interfaces)) {
    for (const entry of list || []) {
      if (entry.family === 'IPv4' && !entry.internal && !entry.address.startsWith('0.')) {
        found.push({ address: entry.address, broadcast: broadcastOf(entry.address, entry.netmask) });
      }
    }
  }
  return found;
}

function discoveryResult(gateways, answered, errors, sent) {
  const replies = [...gateways.values()];
  if (replies.length === 1) return replies[0];
  const result = { ip: null, errors, reached: sent > 0 };
  if (!replies.length) return { ...result, answered: [...answered] };
  const ips = replies.map(reply => reply.ip);
  const ambiguous = new Set(ips).size === ips.length ? ips
    : replies.map(reply => reply.ip + ' via ' + reply.localAddress);
  return { ...result, ambiguous: ambiguous.sort() };
}

function discoverGateway({ localAddress, timeout = 2000, log = () => {}, create = dgram.createSocket,
  interfaces } = {}) {
  const links = (localAddress ? adapters(interfaces).filter(a => a.address === localAddress) : adapters(interfaces));
  if (!links.length) return Promise.reject(new InstallError('No usable network adapter for ENET discovery.'));
  return new Promise(resolve => {
    const sockets = [];
    const gateways = new Map();
    const answered = new Set();
    const errors = [];                 // adapters that could not bind or broadcast at all
    let sent = 0;
    let settled = false;
    const finish = () => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      for (const socket of sockets) { try { socket.close(); } catch { /* already closed */ } }
      resolve(discoveryResult(gateways, answered, errors, sent));
    };
    const timer = setTimeout(finish, timeout);
    const broadcast = (socket, address, to) => socket.send(REQUEST, IDENT_PORT, to, error => {
      if (error) errors.push(address + ' -> ' + to + ': ' + error.message);
      else sent += 1;  // a send is counted only once the OS confirms it left, not merely on the call
    });
    for (const link of links) {
      const socket = create('udp4');
      sockets.push(socket);
      socket.on('error', error => errors.push(link.address + ': ' + error.message));
      socket.on('message', (message, from) => {
        if (message.length < HEADER || message.readUInt16BE(4) !== CONTROL.identification) return;
        // the declared body length must match the datagram, or a malformed reply could inject a gateway
        if (message.readUInt32BE(0) !== message.length - HEADER) return;
        const text = message.subarray(HEADER).toString('latin1');
        const at = text.indexOf('DIAGADR');
        if (at >= 0) {
          const diagadr = text.substr(at + 7, 2);
          answered.add(from.address);
          // separate link-local networks can reuse the same gateway address
          if (diagadr === '10') {
            gateways.set(link.address + '/' + from.address, { ip: from.address, localAddress: link.address });
          }
          log('ENET: ' + from.address + ' answered (DIAGADR ' + diagadr + ') via ' + link.address + '.');
        }
      });
      socket.bind({ address: link.address, port: 0 }, () => {
        try {
          socket.setBroadcast(true);
          broadcast(socket, link.address, '255.255.255.255');
          if (link.broadcast && link.broadcast !== '255.255.255.255') broadcast(socket, link.address, link.broadcast);
        } catch (error) { errors.push(link.address + ': ' + error.message); }
      });
    }
  });
}

module.exports = { discoverGateway, adapters, broadcastOf, IDENT_PORT };
