// SPDX-License-Identifier: GPL-3.0-only
// Sport table selection across installs, connections and identification scans
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { identify } = require('#nbt/identify');
const { profilesFor } = require('#nbt/profiles');
const { CHANNELS, TABLES, fallbackChannels } = require('#nbt/sport-channels');
const { sportDescriptor } = require('#nbt/sport-status');
const { useDetected } = require('../src/renderer/detected-tables');
const channels = require('../../apps/engine-temperatures/installer/channels');
const paths = require('../../apps/engine-temperatures/installer/paths');

const quiet = () => {};
const app = sportDescriptor(paths, null, quiet, channels);
const files = Object.fromEntries(paths.PAYLOAD.map(name => [name, Buffer.from(name)]));
const selected = { 12: 'MEVD172Y', 18: 'GSB231' };
const legacy = '12 580F 1 0.75 1 -48 0\n18 DA12 2 1 1 -48 1\n12 4425 2 0.1 1 0 1\n12 587F 1 0.390625 1 0 0\n';

async function setup(t, dids) {
  const root = await fs.mkdtemp(join(tmpdir(), 'sport-channels-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const session = new FakeHeadUnit(root);
  await session.seed();
  await app.install(app.remote(session), new Map(), files, quiet, quiet, { dids });
  session.close();
  const remote = app.remote(new FakeHeadUnit(root));
  const path = name => session.path(paths.managedPath(name));
  assert.equal(await fs.readFile(path(CHANNELS), 'utf8'), legacy);
  return { remote, path, root };
}

async function detect(remote, transferCode) {
  const session = remote.transport;
  const execute = session.execute.bind(session);
  const indexes = [0x0F1910, 0x0F14B0, 0x0F1480, 0x0F1BD0, 0x0F1650];
  session.execute = async (command, options) => {
    const once = / --once (\d+)$/.exec(command);
    if (!once) return execute(command.replace(/^chmod 755 /, 'chmod 0755 '), options);
    const channel = Math.log2(Number(once[1]));
    const pairs = indexes.map((index, i) => i === channel ? '100 ' + index : '0 0');
    const code = channel === 2 ? transferCode : 0;
    return { code, stdout: Buffer.from(code ? '' : 'S3 0 ' + pairs.join(' ') + '\n'), stderr: Buffer.alloc(0) };
  };
  try {
    return await identify(session, __filename, quiet);
  } finally {
    session.execute = execute;
  }
}

for (const code of [0, 9]) {
  test('8HP and the selected engine survive reconnect and detection with transfer exit ' + code, async t => {
    const { remote } = await setup(t, selected);
    assert.deepEqual(await remote.readChannels(), selected);
    const { units, stopped } = await detect(remote, code);
    if (code) assert.match(stopped, /exit 9/);
    else assert.equal(stopped, undefined);
    assert.equal(units[1].name, '8HP');
    assert.deepEqual(app.fromProfile(profilesFor(units)).settings, selected);
    assert.deepEqual((await app.status(remote, quiet)).dids, { ...selected, units: 'automatic' });
    await app.uninstall(remote, quiet);
    await assert.rejects(fs.stat(remote.transport.path(paths.DIRECTORY)), { code: 'ENOENT' });
  });
}

test('only matching F150 replies resolve older channels, within the current connection', async t => {
  const { remote, path, root } = await setup(t, selected);
  await fs.unlink(path(TABLES));
  const lines = [];
  const state = await app.status(remote, line => lines.push(line));
  assert.ok(lines.some(line => line.includes('ECU 18 matches multiple tables')));
  assert.deepEqual(state.dids, { 12: '', 18: '', units: 'automatic' });
  assert.ok(state.ambiguous[12].includes('MEVD172Y') && state.ambiguous[12].includes('MEVD1724'));
  assert.deepEqual(state.ambiguous[18].sort(),
    ['GKEB23TU', 'GKEG3HY', 'GKEHY23', 'GS100A', 'GSB231', 'GSZFB1', 'GSZFBHY1']);
  await detect(remote, 9);
  assert.deepEqual(await remote.readChannels(), selected);
  assert.deepEqual(await app.status(app.remote(new FakeHeadUnit(root)), quiet), state);
  const partial = channels.match(legacy, null, { 12: 'D72N47A0', 18: 'GSB231' });
  assert.deepEqual(partial, { 12: '', 18: 'GSB231', ambiguous: { 12: state.ambiguous[12] } });
});

test('a table choice outlives a change of the values behind it', async t => {
  const { remote, path } = await setup(t, selected);
  // another address, and a file from before the app read a third value
  for (const text of [legacy.replace('580F', '580E'), legacy.replace(/12 4425.*\n/, '')]) {
    await fs.writeFile(path(CHANNELS), text);
    assert.deepEqual(await remote.readChannels(), selected);
  }
  await fs.unlink(path(TABLES));
  assert.equal(await remote.readChannels(), null);
});

test('explicit tables outrank conflicting identification and a cleared selection removes their identity', async t => {
  const manual = { 12: 'MEVD1724', 18: 'GKEHY23' };
  const { remote, path } = await setup(t, manual);
  await detect(remote, 0);
  assert.deepEqual(await remote.readChannels(), manual);
  await remote.writeSettings(remote.prepareSettings({ dids: {} }));
  assert.deepEqual(await remote.readChannels(), { 12: '', 18: '' });
  await assert.rejects(fs.stat(path(TABLES)), { code: 'ENOENT' });
});

test('Manual gearbox reads nothing from the gearbox, is remembered and gives way to a detected one', async t => {
  const { remote, path } = await setup(t, selected);
  const [engine, gearbox] = app.settingsFields;
  assert.ok(gearbox.options.some(({ value }) => value === 'manual'));
  assert.ok(engine.options.every(({ value }) => value !== 'manual'));
  for (const table of ['MEVD172Y', '']) {
    const dids = { 12: table, 18: 'manual' };
    await remote.writeSettings(remote.prepareSettings({ dids }));
    assert.deepEqual(await remote.readChannels(), dids);
    assert.equal(await fs.readFile(path(CHANNELS), 'utf8'), channels.prepare({ 12: table, 18: '' }).toString());
  }
  await fs.unlink(path(TABLES));
  assert.deepEqual(await remote.readChannels(), { 12: '', 18: '' });
  assert.throws(() => channels.prepare({ 12: 'manual', 18: '' }), /Unknown engine control unit table: manual/);
  assert.deepEqual(useDetected({ 12: '', 18: 'manual' }, { 18: 'GSB231' }, { 12: '', 18: '' }).values,
    { 12: '', 18: 'GSB231' });
});

test('a failed table write cannot leave a stale choice for identical channels', async t => {
  const { remote } = await setup(t, selected);
  remote.transport.corrupt = TABLES;
  const settings = remote.prepareSettings({ dids: { 12: 'MEVD1724', 18: 'GKEHY23' } });
  await assert.rejects(remote.writeSettings(settings), /Read-back mismatch/);
  assert.deepEqual(await remote.readChannels(), channels.match(legacy));
  assert.ok((await remote.readChannels()).ambiguous[18].includes('GSB231'));
});

test('missing and corrupt table names cannot select an unrelated profile', () => {
  for (const data of ['{', 'null', '{"12":"GSB231"}', '{"12":"NOPE","18":""}\n']) {
    assert.deepEqual(channels.match(legacy, data), channels.match(legacy));
  }
  assert.equal(channels.match(legacy + '-\n'), null);
  assert.deepEqual(channels.match(null), { 12: '', 18: '' });
  assert.equal(fallbackChannels().prepare(), null);
  assert.equal(fallbackChannels().match('-\n-\n-\n-\n'), null);
});
