// SPDX-License-Identifier: GPL-3.0-only
// a simulated car for tests without one: gateway, diagnostics and an SSH login to a head unit that keeps its state
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { createFaults } = require('./faults');
const { startDiagnostics, startIdentification } = require('./gateway');
const { createHeadUnit, removeDisk } = require('./head-unit');
const { createSsh } = require('./ssh');
const { createState } = require('./state');

const RESTART_MS = 3000;
const ABANDONED = '/fs/ram3/mynbt-manager.lock/another-manager';
const NOTHING = { code: 1, stdout: Buffer.alloc(0), stderr: Buffer.alloc(0) };
const later = (work, ms) => setTimeout(() => work().catch(() => {}), ms);

function recorder(log) {
  return (list, name) => item => {
    list.push(item);
    log(name + ' ' + item);
  };
}

// a command as the head unit runs it, unless a fault comes first
function runner({ unit, faults, record, drop }) {
  return async (command, stdin) => {
    record(command);
    if (faults.take('lock-left')) await unit.shell(`mkdir -p '${ABANDONED}'`);
    // slow: the seconds that each received file takes
    if (faults.get('slow') && command.startsWith('cat > ')) await delay(Number(faults.get('slow')) * 1000);
    if (!faults.drops(command)) return unit.run(command, stdin);
    drop();
    return NOTHING;
  };
}

async function startSimCar({ host = '127.0.0.1', gatewayPort = 6801, identPort = 6811, sshPort = 2222, ssh = 'open',
  password, diagadr = '10', huIp = '169.254.199.99', payload, faults: chosen, restartMs = RESTART_MS,
  log = () => {} } = {}) {
  if (!password) throw new Error('The simulated car needs a password.');
  const [uds, commands, parts] = [[], [], []];
  const recorded = recorder(log);
  const faults = createFaults(chosen);
  const root = await fs.mkdtemp(join(tmpdir(), 'sim-car-'));
  let server;
  let coming;
  let closed = false;

  // the answer to the request that caused it leaves before the head unit goes down
  const restart = () => new Promise(done => later(async () => {
    log('The head unit restarts.');
    await server.shut();
    await unit.restart();
    coming = later(async () => {
      state.starts += 1;
      if (state.open && !closed) await server.open();
      done();
    }, restartMs);
  }, 100));
  const unit = createHeadUnit({ root, payload, onReset: restart });
  const state = createState({ open: ssh === 'open', huIp, faults, onReset: restart,
    onSsh: open => later(() => open ? server.open() : server.shut(), 50) });
  const run = runner({ unit, faults, record: recorded(commands, 'SSH'), drop: () => server.dropSessions() });
  const close = async () => {
    closed = true;
    clearTimeout(coming);
    await Promise.all(parts.splice(0).map(part => part.close()));
    await removeDisk(root);
  };
  const start = async part => {
    parts.push(await part);
    return parts.at(-1);
  };
  try {
    await unit.seed();
    server = await start(createSsh({ host, port: sshPort, password, run }));
    const ident = await start(startIdentification({ host, port: identPort, diagadr, faults }));
    const gateway = await start(startDiagnostics({ host, port: gatewayPort, record: recorded(uds, 'UDS'),
      reply: request => faults.get('silent') ? null : state.answer(request) }));
    if (state.open) await server.open();
    return { gatewayPort: gateway.port, identPort: ident.port, sshPort: server.port, uds, commands, close, faults,
      state, restart, shell: unit.shell, sessions: server.sessions, dropSessions: server.dropSessions,
      freezeSessions: server.freezeSessions };
  } catch (error) {
    await close();
    throw error;
  }
}

module.exports = { startSimCar };

if (require.main === module) require('./main').main(startSimCar);
