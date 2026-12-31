// SPDX-License-Identifier: GPL-3.0-only
// finds the car's gateway from a phone, with the answers that the Manager expects from its own broadcast search
const { randomInt } = require('node:crypto');
const os = require('node:os');
const { InstallError } = require('#nbt/errors');
const { discover, isLinkLocal, listAdapters, subnetHosts } = require('#nbt/discover');
const { identifyDirect, sweep: sweepAddresses, touch: touchAddress } = require('./gateway-search');

const GATEWAY = '10';
const SMALL = 254;
// what a send gives while iOS has not allowed the local network
const NOT_ALLOWED = 'EHOSTUNREACH';
// Wi-Fi and Ethernet; mobile data and VPN have other names
const ADAPTER = /^(en|eth|wlan)\d/;
const WIFI = /^(en0|wlan\d+)$/;

function around(address) {
  const prefix = address.slice(0, address.lastIndexOf('.') + 1);
  return Array.from({ length: 254 }, (_, index) => prefix + (index + 1));
}

// the ENET link when there is one; some adapters give out 192.168 addresses instead
function linkFor(localAddress, interfaces) {
  const all = listAdapters(interfaces).filter(({ name }) => ADAPTER.test(name));
  const linked = all.filter(({ linkLocal }) => linkLocal);
  const usable = localAddress ? all.filter(({ address }) => address === localAddress) : linked.length ? linked : all;
  if (!usable.length) throw new InstallError('No usable network adapter for ENET discovery.');
  if (usable.length > 1) throw new InstallError('Choose the network adapter connected to the head unit.');
  return usable[0].address;
}

// another address each time: the phone remembers for a while that one did not answer
async function accessFrom(own, touch) {
  const answers = await Promise.all(own.map(({ address }) => {
    const others = around(address).filter(host => host !== address);
    return touch(others[randomInt(others.length)], address).catch(error => error.code);
  }));
  return answers.length > 0 && answers.every(code => code === NOT_ALLOWED) ? 'off' : 'on';
}

// a packet is easily lost on Wi-Fi; the long search is not repeated, because it takes half a minute
const searchWith = (sweep, onSearch) => async (hosts, localAddress) => {
  if (hosts.length <= SMALL) {
    const first = await sweep({ hosts, localAddress });
    return first.gateway || first.ambiguous.length ? first : sweep({ hosts, localAddress });
  }
  onSearch(true);
  try {
    return await sweep({ hosts, localAddress });
  } finally {
    onSearch(false);
  }
};

function createNetwork({ interfaces = os.networkInterfaces, supplied = () => ({}), sweep = sweepAddresses,
  identify = identifyDirect, touch = touchAddress, onSearch = () => {} } = {}) {
  const known = new Map();
  const search = searchWith(sweep, onSearch);

  // Android does not let Node list the adapters
  function list() {
    try {
      return interfaces();
    } catch {
      return supplied();
    }
  }

  async function vinOf(ip, link) {
    const reply = await identify(ip, { localAddress: link }).catch(() => null);
    return reply?.diagadr === GATEWAY ? reply.vin : null;
  }

  async function discoverGateway({ localAddress, log = () => {} } = {}) {
    const link = linkFor(localAddress, list());
    const hosts = (isLinkLocal(link) ? [...subnetHosts(new Set())] : around(link)).filter(host => host !== link);
    log(`Asking ${hosts.length} addresses for the gateway from ${link} ...`);
    const { gateway, ambiguous, sent, sendErrors } = await search(hosts, link);
    if (ambiguous.length) return { ip: null, ambiguous, reached: true, errors: [] };
    if (!gateway) return { ip: null, reached: sent > 0, errors: Object.keys(sendErrors) };
    return { ip: gateway, localAddress: link };
  }

  // a search takes half a minute, so a check that changes nothing asks the car it already knows
  async function check(options = {}) {
    const link = linkFor(options.localAddress, list());
    const before = known.get(link);
    if (before && await vinOf(before.ip, link) === before.vin) return { ip: before.ip, localAddress: link };
    known.delete(link);
    const found = await discoverGateway(options);
    const vin = found.ip && await vinOf(found.ip, link);
    if (vin) known.set(link, { ip: found.ip, vin });
    return found;
  }

  async function vinOfCar(options = {}) {
    await check(options);
    return known.get(linkFor(options.localAddress, list()))?.vin ?? null;
  }

  async function findGateways(link) {
    const { ip, ambiguous = [] } = await discoverGateway({ localAddress: link });
    return ip ? [ip] : ambiguous;
  }

  // a phone has no "arp" program to ask
  const findHeadUnit = options => discover({ ...options, neighbours: async () => [],
    ownAddresses: () => listAdapters(list()).filter(({ linkLocal }) => linkLocal).map(({ address }) => address) });
  // mobile data and VPN lead to no car
  const own = () => listAdapters(list()).filter(({ name }) => ADAPTER.test(name));
  const access = () => accessFrom(own(), touch);
  const adapters = () => own().map(adapter =>
    ({ ...adapter, name: WIFI.test(adapter.name) ? 'Wi-Fi' : 'Cable (' + adapter.name + ')' }));
  return { access, adapters, check, discover: discoverGateway, findGateways, findHeadUnit, vinOf: vinOfCar };
}

module.exports = { createNetwork };
