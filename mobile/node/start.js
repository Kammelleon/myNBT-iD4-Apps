// SPDX-License-Identifier: GPL-3.0-only
// starts the Manager's handlers from the files that the phone build copied
const { existsSync, readFileSync } = require('node:fs');
const { join, resolve } = require('node:path');
const { discoverApps } = require('#main/apps');
const { consentStore } = require('#main/consent');
const { registerHandlers } = require('#main/ipc');
const { sessionLog } = require('#main/session-log');
const { restoreSsh, unlockSsh } = require('#nbt/enet/index');
const { connect: connectGateway } = require('#nbt/enet/transport');
const { restartHeadUnit } = require('#nbt/restart');
const { connect } = require('#nbt/ssh');
const { consentGate } = require('./consent-gate');
const { phoneHost } = require('./host');
const { carStore, guardCar } = require('./known-car');
const { createQuestion } = require('./question');
const { createRecords } = require('./records');
const { sessionGuard } = require('./session-guard');

const ROOT = resolve(__dirname, '../..');

function dates() {
  const file = join(ROOT, 'build/app-dates.json');
  return existsSync(file) ? JSON.parse(readFileSync(file, 'utf8')) : {};
}

const answer = work => async args => {
  try {
    return { value: await work(args) };
  } catch (error) {
    return { error: error.message };
  }
};

// vinOf and access tell which car is on the link and whether the phone allows the app on the network
function start({ userData, system, vinOf = async () => null, access = async () => 'on', connectHeadUnit = connect,
  transport = (ip, link) => connectGateway(ip, { localAddress: link }), openSsh = unlockSsh, closeSsh = restoreSsh,
  restart = restartHeadUnit, ...options }) {
  const { version } = JSON.parse(readFileSync(join(ROOT, 'package.json'), 'utf8'));
  const question = createQuestion(system.post);
  const gate = consentGate(consentStore(userData));
  const session = sessionGuard(system);
  const car = guardCar({ store: carStore(userData), ask: question.ask, vinOf,
    connect: session.watch(connectHeadUnit), transport });
  const { host, call } = phoneHost(system, (channel, listener) =>
    gate(channel, car.wrap(channel, session.wrap(channel, listener))));
  host.handle('phone:access', async () => ({ value: await access() }));
  host.handle('phone:car-answer', async args => ({ value: question.answer(args) }));
  const records = createRecords({ folder: join(userData, 'ssh-state'), share: system.share });
  host.handle('phone:record-save', answer(records.save));
  host.handle('phone:record-add', answer(records.add));
  const journal = sessionLog({ folders: [join(userData, 'logs')], home: userData });
  journal.write(`myNBT Apps Manager ${version}, ${process.platform} ${process.arch}, ` +
    `started ${new Date().toISOString()}`);
  const apps = discoverApps(ROOT, { picture: file => 'pictures/' + file, dates });
  const { isBusy } = registerHandlers({ root: ROOT, payload: join(ROOT, 'payload'), userData, host, apps, journal,
    connectHeadUnit: car.connectHeadUnit, openSsh: car.bound(openSsh), closeSsh: car.bound(closeSsh),
    restart: session.inFront(restart), ...options });
  return { apps, call, isBusy, journal, session };
}

module.exports = { ROOT, start };
