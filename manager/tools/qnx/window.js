// SPDX-License-Identifier: GPL-3.0-only
// the Manager's main process without its window, connected to the QNX machine; every command it sends is kept
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join, resolve } = require('node:path');
const { startMachine } = require('./machine');

const ROOT = resolve(__dirname, '../../..');
const RAM = '/fs/ram3';
// what a shell or a program says about a command it does not have or does not understand
const MISUSE = /not found|unknown option|illegal option|invalid option|syntax error|usage|cannot execute|not executable/i;

async function openManager(name, { packages = {} } = {}) {
  const folder = join(ROOT, 'build/qnx', name);
  await fs.rm(folder, { recursive: true, force: true });
  const machine = await startMachine(folder);
  const handlers = new Map();
  const logs = join(folder, 'logs');
  const electron = { BrowserWindow: { fromWebContents: () => null }, ipcMain: { handle: (channel, run) => handlers.set(channel, run) },
    net: {}, shell: { openPath: async () => '' } };
  require.cache[require.resolve('electron')] = { loaded: true, exports: electron };
  const { registerHandlers } = require('#main/ipc');
  const { sessionLog } = require('#main/session-log');
  const { connect } = require('#nbt/ssh');
  const { DISCLAIMER_CHECKS } = require('#main/consent');
  const sent = [];
  const lines = [];
  const hooks = {};
  let current;

  async function connectHeadUnit(options, log, lost) {
    const session = await connect(options, log, lost);
    let closed = false;
    async function execute(command, how) {
      await hooks.before?.(command, session);
      const result = await session.execute(command, { ...how, check: false });
      const stderr = result.stderr.toString().trim();
      sent.push({ command, code: result.code, stderr });
      assert.ok(![-1, 126, 127].includes(result.code) && !MISUSE.test(stderr),
        `${command}\n-> ${result.code} ${stderr}`);
      if (how.check && result.code !== 0) throw new Error(`Command failed (${result.code}): ${command}\n${stderr}`);
      return result;
    }
    current = {
      ...session, execute,
      get closed() { return closed; },
      close() { closed = true; session.close(); },
    };
    return current;
  }

  registerHandlers({ root: ROOT, payload: join(ROOT, 'build/payload'), userData: join(folder, 'user'), connectHeadUnit,
    journal: sessionLog({ folders: [logs] }),
    hostPrompt: (_sender, key) => key.action === 'confirm' && key.fingerprint === machine.fingerprint,
    adapters: () => [], downloads: { load: async (app, version) => app.loadPackage(packages[version]), list: async () => [] } });
  const frame = {};
  const sender = { mainFrame: frame, isDestroyed: () => false, send: (_channel, data) => lines.push(data) };

  async function call(channel, args = {}) {
    const { error, value } = await handlers.get('installer:' + channel)({ sender, senderFrame: frame }, args);
    if (error) throw new Error(error);
    return value;
  }

  async function shell(command, stdin = '') {
    const { stdout } = await machine.session.execute(command, { stdin: Buffer.from(stdin), timeout: 60, check: true });
    return stdout.toString();
  }

  await fs.mkdir(logs, { recursive: true });
  await call('consent', { checks: DISCLAIMER_CHECKS });
  return {
    call, hooks, lines, logs, sent, shell, session: () => current,
    connect: () => call('connect', { host: '127.0.0.1', port: machine.port, user: 'root', password: '' }),
    checkAccess: () => call('check-access', { host: '127.0.0.1', port: machine.port, user: 'root', password: '' }),
    operate: (id, operation, more) => call('operate', { id, operation, ...more }),
    // a restart of the head unit empties its RAM folder and nothing else
    restart: () => shell(`rm -rf ${RAM}/* ${RAM}/.mynbt*`),
    drop: () => current.close(),
    async stop() {
      machine.stop();
      await fs.writeFile(join(folder, 'commands.json'), JSON.stringify(sent, null, 1));
    },
  };
}

module.exports = { openManager, ROOT, RAM };
