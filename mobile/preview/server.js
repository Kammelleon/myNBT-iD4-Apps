// SPDX-License-Identifier: GPL-3.0-only
// the phone app in a browser on this computer, connected to the simulated car
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { parseArgs } = require('node:util');
const { startSimCar } = require('../../manager/tools/sim-car');
const { onPortsOf, sendAtOnce } = require('../../manager/tools/sim-car/manager');
const { BUILT_IN_PASSWORD } = require('#nbt/built-in-password');
const { ROOT } = require('../build/manager-files');
const { build } = require('../build');
const { serve } = require('./http');

const HOST = '127.0.0.1';
const ADDRESS = '169.254.199.99';

// the page keeps the car's usual address; its connections go to the simulated one
function towardsCar(car, node) {
  const { connect } = require(join(node, 'manager/src/nbt/ssh.js'));
  const enet = require(join(node, 'manager/src/nbt/enet/index.js'));
  const { restartHeadUnit } = require(join(node, 'manager/src/nbt/restart.js'));
  sendAtOnce(require(join(node, 'node_modules/ssh2')).Client);
  const ports = onPortsOf(car);
  const over = action => options => action({ ...ports, ...options });
  return {
    adapters: () => [{ name: 'Simulated ENET adapter', address: '169.254.10.20', linkLocal: true, virtual: false }],
    connectHeadUnit: (options, log, lost) =>
      connect({ ...options, host: HOST, port: car.sshPort, localAddress: undefined }, log, lost),
    transport: ports.connectTransport,
    vinOf: async options => (await enet.sshState({ ...options, ...ports })).vin,
    findHeadUnit: async () => ({ host: ADDRESS, port: 22, localAddress: '169.254.10.20' }),
    restart: (session, link, log) => restartHeadUnit(session, link, log, { findGateways: async () => [HOST] }),
    probeSshState: over(enet.sshState), openSsh: over(enet.unlockSsh),
    closeSsh: over(enet.restoreSsh), forceClose: over(enet.forceCloseSsh),
  };
}

async function startPreview({ folder, port = 8080, listen = HOST, publicPort, payload, car: options = {} }) {
  const dist = join(folder, 'dist');
  const node = join(dist, 'nodejs');
  const page = { transport: 'transport-preview.js', connect: true, more: join(__dirname, 'page') };
  await build(dist, { page, ...payload && { payload } });
  const { start } = require(join(node, 'mobile/node/start.js'));
  // the restart goes to the gateway's fixed port 6801, so the car listens there
  const car = await startSimCar({ gatewayPort: 6801, identPort: 0, sshPort: 0, password: BUILT_IN_PASSWORD,
    payload: join(node, 'payload'), ...options });
  let web;
  const system = { post: message => web.post(message), openLink: async () => {}, share: async () => {},
    confirm: async () => true, fetch: (url, how) => fetch(url, how) };
  const app = start({ userData: join(folder, 'user'), system, ...towardsCar(car, node) });
  web = await serve({ folder: dist, call: app.call, port, host: listen, publicPort });
  return { car, port: web.port, session: app.session, user: join(folder, 'user'),
    close: () => Promise.all([web.close(), car.close()]) };
}

async function main() {
  const { values } = parseArgs({ options: { listen: { type: 'string', default: HOST }, open: { type: 'boolean' },
    fresh: { type: 'boolean' } } });
  const folder = join(ROOT, 'build/preview');
  if (values.fresh) await fs.rm(join(folder, 'user'), { recursive: true, force: true });
  await fs.mkdir(folder, { recursive: true });
  const preview = await startPreview({ folder, listen: values.listen, car: { ssh: values.open ? 'open' : 'locked' } });
  console.log('Open http://localhost:' + preview.port + ' in a browser. No car is connected.');
  for (const signal of ['SIGINT', 'SIGTERM']) process.once(signal, () => preview.close().then(() => process.exit()));
}

if (require.main === module) main();

module.exports = { startPreview };
