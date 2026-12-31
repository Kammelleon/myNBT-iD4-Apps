// SPDX-License-Identifier: GPL-3.0-only
// the Manager's handlers without a window, connected to the simulated car
const net = require('node:net');
const { resolve } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { Client } = require('ssh2');
const { registerHandlers } = require('#main/ipc');
const { DISCLAIMER_CHECKS } = require('#main/consent');
const { sshState, unlockSsh, restoreSsh, forceCloseSsh } = require('#nbt/enet/index');
const { tcpState, probeSsh, waitForSsh } = require('#nbt/enet/probe');
const { connect: gatewayConnect } = require('#nbt/enet/transport');
const { restartHeadUnit } = require('#nbt/restart');

const ROOT = resolve(__dirname, '../../..');
const HOST = '127.0.0.1';

// many small packets wait for each other on a loopback link, which makes every command take 130 ms
function sendAtOnce({ prototype }) {
  const { connect } = prototype;
  prototype.connect = function connectAtOnce(options) {
    this.once('ready', () => this.setNoDelay(true));
    return connect.call(this, options);
  };
}
sendAtOnce(Client);

// the car's fixed ports 22 and 6801 are other ones here
function onPortsOf(car, host = HOST) {
  const there = { port: car.sshPort };
  const connect = options => net.connect({ ...options, port: car.gatewayPort });
  return {
    discover: async () => ({ ip: host, localAddress: undefined }), localAddresses: [],
    connectTransport: () => gatewayConnect(host, { connect, timeout: 1000 }),
    tcpState: () => tcpState(host, there), probe: () => probeSsh(host, there), verify: () => waitForSsh(host, there),
  };
}

async function openManager(car, { userData, password, payload, packages = {}, confirm = async () => true, ...more }) {
  const handlers = new Map();
  const events = [];
  const ports = onPortsOf(car);
  const host = { handle: (channel, listener) => handlers.set(channel, listener), fetch: async () => {},
    openLink: async () => {}, openFolder: async () => {}, confirmForceClose: confirm };
  registerHandlers({ root: ROOT, payload, userData, host, adapters: () => [],
    downloads: { load: async (app, version) => app.loadPackage(packages[version]), list: async () => [] },
    restart: (session, link, log) => restartHeadUnit(session, link ?? HOST, log),
    probeSshState: options => sshState({ ...options, ...ports }),
    openSsh: options => unlockSsh({ ...options, ...ports }),
    closeSsh: options => restoreSsh({ ...options, ...ports }),
    forceClose: options => forceCloseSsh({ ...options, ...ports }),
    ...more });
  const peer = { trusted: true, window: {}, gone: () => false, send: (name, data) => events.push([name, data]) };
  async function call(channel, args = {}) {
    const { error, value } = await handlers.get('installer:' + channel)(args, peer);
    if (error) throw new Error(error);
    return value;
  }
  const login = { host: HOST, port: car.sshPort, user: 'root', password };
  const connect = () => call('connect', login);
  // the head unit is back when its SSH port answers again
  async function reconnect() {
    for (let tries = 0; await tcpState(HOST, { port: car.sshPort }) !== 'open'; tries += 1) {
      if (tries > 100) throw new Error('The simulated car did not come back.');
      await delay(100);
    }
    return connect();
  }
  await call('consent', { checks: DISCLAIMER_CHECKS });
  const operate = (id, operation, options) => call('operate', { id, operation, ...options });
  return { call, connect, reconnect, events, operate };
}

module.exports = { HOST, openManager, onPortsOf, sendAtOnce };
