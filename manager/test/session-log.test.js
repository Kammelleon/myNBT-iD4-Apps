// SPDX-License-Identifier: GPL-3.0-only
// the Manager's own log, and the head unit's logs in a folder of their own
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join, resolve } = require('node:path');
const { test } = require('node:test');

const handlers = new Map();
const shown = [];
require.cache[require.resolve('electron')] = { loaded: true, exports: {
  ipcMain: { handle: (channel, run) => handlers.set(channel, run) }, shell: { openPath: async path => shown.push(path) } } };
const { registerHandlers } = require('#main/ipc');
const { sessionLog } = require('#main/session-log');
const { SYSTEM, HMI_DIRECTORY } = require('#nbt/access');

function logTestLogin(remote) {
  return async ({ verifyHostKey }) => {
    await verifyHostKey({ fingerprint: 'SHA256:' + 'A'.repeat(43), type: 'test' }, new AbortController().signal);
    return {
      ...remote,
      async execute(command, how) {
        if (command !== SYSTEM && command !== HMI_DIRECTORY) return remote.execute(command, how);
        const stdout = Buffer.from(command === SYSTEM ? 'QNX\nx86pc\n6.5.0\n' : '');
        return { code: 0, stdout, stderr: Buffer.alloc(0) };
      },
    };
  };
}

const now = () => new Date(2026, 0, 2, 3, 4, 5, 6);
const folder = async t => {
  const path = await fs.mkdtemp(join(tmpdir(), 'manager-log-'));
  t.after(() => fs.rm(path, { recursive: true, force: true }));
  return path;
};

test('every start has its own file, also two in one second, and a folder that cannot be made is passed over', async t => {
  const root = await folder(t);
  const logs = join(root, 'mynbt/logs');
  sessionLog({ folders: [logs], now }).write('first');
  sessionLog({ folders: [logs], now }).write('second');
  assert.deepEqual((await fs.readdir(join(logs, 'installer'))).sort(), ['2026-01-02_03-04-05-2.log', '2026-01-02_03-04-05.log']);
  assert.equal(await fs.readFile(join(logs, 'installer/2026-01-02_03-04-05.log'), 'utf8'), '03:04:05.006 first\n');
  await fs.writeFile(join(root, 'file'), '');
  const other = sessionLog({ folders: [join(root, 'file/logs'), join(root, 'spare')], now });
  other.write('kept');
  assert.equal(other.folder, join(root, 'spare'));
  assert.match(await fs.readFile(other.path, 'utf8'), /kept/);
  const none = sessionLog({ folders: [join(root, 'file/logs')], now });
  none.write('lost');
  assert.equal(none.path, null);
});

test('commands, failures and answers are written without the password, file contents, the user folder and a VIN', async t => {
  const root = await folder(t);
  const journal = sessionLog({ folders: [root], home: 'C:\\Users\\Someone' });
  const session = { async execute(command) {
    if (command === 'bad') throw new Error('Timeout: bad');
    return { code: 1, stdout: Buffer.from('contents'), stderr: Buffer.from('no such file') };
  }, close() {} };
  registerHandlers({ root: resolve(__dirname, '../..'), payload: '', userData: root, downloads: {}, journal, adapters: () => [],
    hostPrompt: () => true, connectHeadUnit: logTestLogin(session),
    manage: (app, nbt) => ({ status: () => app.status(nbt) }),
    apps: new Map([['one', { id: 'one', name: 'One', remote: session => session, async status(nbt) {
      await nbt.execute('cat file', { stdin: Buffer.from('secret') });
      await nbt.execute('bad', {});
    } }]]) });
  const frame = {};
  const event = { senderFrame: frame, sender: { mainFrame: frame, isDestroyed: () => false, send() {} } };
  await handlers.get('installer:connect')(event, { host: 'h', port: 22, user: 'root', password: 'hunter2' });
  journal.write('C:\\Users\\Someone\\x WBA12345678901234');
  const text = await fs.readFile(journal.path, 'utf8');
  assert.match(text, /> connect \{"host":"h","port":22,"user":"root"\}/);
  assert.match(text, /\$ cat file\n +-> 1, \d+ ms, 6 B sent, 8 B received\n +no such file/);
  assert.match(text, /\$ bad\n +-> failed after \d+ ms: Timeout: bad/);
  assert.match(text, /< connect done in \d+ ms/);
  assert.match(text, /~\\x <17 characters removed>/);
  assert.doesNotMatch(text, /hunter2|secret|contents|Someone/);
});

test('one click saves the logs of all installed apps apart from the Manager\'s own, and shows the folder', async t => {
  const root = await folder(t);
  const journal = sessionLog({ folders: [root] });
  const app = (id, installed, text) => [id, { id, name: id, remote: session => session, status: async () => ({ installed }),
    async saveLogs(_nbt, output) {
      if (!text) throw new Error(id + ' logs unavailable');
      await fs.writeFile(join(output, id + '.log'), text);
    } }];
  const apps = new Map([app('one', true, 'of one'), app('gone', false, 'not read'), app('empty', true, null)]);
  registerHandlers({ root: resolve(__dirname, '../..'), payload: '', userData: join(root, 'installer'), downloads: {},
    journal, adapters: () => [], apps, hostPrompt: () => true, connectHeadUnit: logTestLogin({ execute() {}, close() {} }),
    manage: () => ({ status: async () => ({}) }) });
  const frame = {};
  const event = { senderFrame: frame, sender: { mainFrame: frame, isDestroyed: () => false, send() {} } };
  const call = (channel, args) => handlers.get('installer:' + channel)(event, args);
  assert.match((await call('download-logs')).error, /Connect to the head unit first/);
  await call('connect', { host: 'h', port: 22, user: 'root', password: '' });
  const { value } = await call('download-logs');
  assert.deepEqual(await fs.readdir(value.folder), ['one.log']);
  assert.equal(shown.at(-1), value.folder);
  assert.deepEqual((await fs.readdir(root)).sort(), ['installer', 'nbt']);
  apps.delete('one');
  assert.match((await call('download-logs')).error, /empty logs unavailable/);
  assert.equal((await fs.readdir(join(root, 'nbt'))).length, 1);
});
