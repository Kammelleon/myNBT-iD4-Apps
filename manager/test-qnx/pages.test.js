// SPDX-License-Identifier: GPL-3.0-only
// every operation on the apps that come with the Manager, against real QNX commands
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { after, before, test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { RT } = require('#nbt/phone/paths');
const { payloads } = require('#nbt/style-choice');
const { RESET_COMMAND } = require('#nbt/restart');
const { framework } = require('../tools/qnx/framework');
const { openManager, ROOT } = require('../tools/qnx/window');

// NBT_TEST_APPS=boost-sport,g-force: only these, so that several runs can share the work
const only = process.env.NBT_TEST_APPS?.split(',');
const pages = [...discoverApps(ROOT)].filter(([id, app]) => !app.releases && (!only || only.includes(id)));
const ENGINE = { 'boost-and-torque': { 12: 'MEVD172' } };
let manager;

before(async () => {
  manager = await openManager(['pages', ...only ?? []].join('-'));
  await framework(manager, ROOT, pages.map(([id]) => id));
});
after(() => manager?.stop());

const folderOf = app => app.remote({}).paths.DIRECTORY;
const present = path => manager.shell(`test -e '${path}' && echo yes || echo no`).then(text => text.trim() === 'yes');

test('a head unit without any app', async () => {
  for (const [id, state] of Object.entries(await manager.connect())) assert.equal(state.installed, false, id + ': ' + state.error);
});

for (const [id, app] of pages) {
  const { paths } = app.remote({});
  const installed = async () => {
    const state = await manager.operate(id, 'install', ENGINE[id] && { settings: { dids: ENGINE[id] } });
    const now = await manager.operate(id, 'status');
    assert.ok(now.installed && now.flags.armed, JSON.stringify([state, now]));
    assert.deepEqual(await manager.operate(id, 'check-update'), { current: true });
  };

  // an app that asks the car first gets no answer here, says so once and goes with the next try
  const uninstall = async () => {
    if (app.beforeRemoval) await assert.rejects(manager.operate(id, 'uninstall'), /the car gave no clear answer/);
    return manager.operate(id, 'uninstall');
  };

  test(app.name + ': install, reinstall, check for updates and logs', async () => {
    await installed();
    const list = (await manager.shell(`ls -l '${folderOf(app)}'`)).split('\n');
    for (const name of paths.EXECUTABLE) assert.match(list.find(line => line.endsWith(' ' + name)), /^-rwxr-xr-x/);
    for (const name of paths.OBSOLETE) await manager.shell(`echo old > '${paths.managedPath(name)}'`);
    if (paths.OBSOLETE.length) assert.deepEqual(await manager.operate(id, 'check-update'), { current: false });
    await installed();
    for (const name of paths.OBSOLETE) assert.equal(await present(paths.managedPath(name)), false, name);
    await manager.shell(`echo old > '${paths.managedPath(paths.LIBRARY)}'`);
    assert.deepEqual(await manager.operate(id, 'check-update'), { current: false });
    await installed();
    await assert.rejects(manager.operate(id, 'logs'), /unavailable/);
    await manager.shell(`echo 'load: attempt recorded' > '${paths.LOG}'`);
    await manager.shell(`mkdir -p '${paths.LOGS.DISK}' && echo 'TROUBLE in 5 s' > '${paths.LOGS.DISK}/session-2.log'`);
    for (const folder of [(await manager.operate(id, 'logs')).folder, (await manager.call('download-logs')).folder]) {
      assert.match(folder, /logs.nbt.20\d\d-/);
      assert.match(await fs.readFile(`${folder}/${paths.LOGS.name}-page.log`, 'utf8'), /attempt recorded/);
      assert.match(await fs.readFile(`${folder}/${paths.LOGS.name}-session-2.log`, 'utf8'), /^TROUBLE/);
    }
  });

  if (id === 'boost-and-torque') {
    test('Boost and torque: switch engine tables and disable the reader', async () => {
      const choose = table => manager.operate(id, 'install', { settings: { dids: { 12: table, units: 'metric' } } });
      const dids = paths.managedPath('dids');
      const saved = paths.managedPath('dids.sgbd');
      assert.equal(await manager.shell(`cat '${dids}'`), '12 4205 0.078125 4201 0.0390625\n');
      // no car behind this head unit: a table that only its own engine may use is refused before anything changes
      await assert.rejects(choose('D73N57E0'), /Cannot confirm that the engine control unit is D73N57E0/);
      assert.equal(await manager.shell(`cat '${dids}'`), '12 4205 0.078125 4201 0.0390625\n');
      assert.equal((await manager.operate(id, 'status')).dids[12], 'MEVD172');
      await choose('D83BX7C0');
      assert.equal(await manager.shell(`cat '${dids}'`), '12 4841 0.1525902 4CF0 0.030518\n');
      assert.equal(await manager.shell(`cat '${saved}'`), 'D83BX7C0\n');
      assert.equal((await manager.operate(id, 'status')).dids[12], 'D83BX7C0');
      await choose('');
      for (const path of [dids, saved]) {
        assert.equal(await present(path), false);
        assert.equal(await present(path + '.tmp'), false);
      }
      assert.deepEqual((await manager.operate(id, 'status')).dids, { 12: '', units: 'metric' });
      await manager.shell(`rm -r '${paths.STOP}'`);
      assert.equal(await app.runReader(app.remote(manager.session()), manager.logs, null, () => {}), 2);
      await installed();
    });
  }

  if (app.settingsFields?.some(({ key }) => key === 'units')) {
    test(app.name + ': the units chosen at install, then changed on the NBT, are read back and kept', async () => {
      const values = Object.fromEntries(app.settingsFields.map(({ key, value }) => [key, value]));
      const units = paths.managedPath('units');
      await manager.operate(id, 'install', { settings: { dids: { ...values, ...ENGINE[id], units: 'imperial' } } });
      assert.equal(await manager.shell(`cat '${units}'`), 'imperial\n');
      assert.equal((await manager.operate(id, 'status')).dids.units, 'imperial');
      await manager.shell(`echo metric > '${units}'`);
      assert.equal((await manager.operate(id, 'status')).dids.units, 'metric');
      await installed();
      assert.equal(await manager.shell(`cat '${units}'`), 'metric\n');
      assert.equal(await present(units + '.tmp'), false);
    });
  }

  if (app.styles) {
    test(app.name + ': every style installs over the one before it and is read back', async () => {
      const word = paths.managedPath('style');
      for (const { style, dids = ENGINE[id] } of [...payloads(app), payloads(app)[0]]) {
        await manager.operate(id, 'install', { style, ...(dids && { settings: { dids } }) });
        const state = (await manager.connect())[id];
        assert.ok(state.installed && !state.error, JSON.stringify(state));
        assert.equal(state.style, style);
        assert.equal(await manager.shell(`cat '${word}'`), style + '\n');
        assert.deepEqual(await manager.operate(id, 'check-update', { style }), { current: true });
      }
      await assert.rejects(manager.operate(id, 'install', { style: '../bars' }), /Unknown style/);
      assert.equal(await present(word + '.tmp'), false);
    });
  }

  test(app.name + ': Restart NBT is no failed start, unless the restart is refused', async () => {
    const attempt = paths.managedPath('attempt');
    const reset = code => manager.shell(`mkdir -p ${RT} && cat > ${RT}/nbt_reset && chmod 755 ${RT}/nbt_reset`,
      `#!/bin/sh\nexit ${code}\n`);
    await manager.shell(`touch '${attempt}'`);
    await reset(3);
    await assert.rejects(manager.call('restart'), /nbt_reset failed \(3\)/);
    assert.equal(await present(attempt), true);
    await reset(0);
    await manager.call('restart');
    assert.equal(await present(attempt), false);
    await manager.shell(`rm -r ${RT}`);
    await manager.connect();
  });

  test(app.name + ': uninstall, restart, gone, and installed again', async () => {
    assert.equal((await uninstall()).restartRequired, true);
    assert.equal((await manager.connect())[id].restartRequired, true);
    await assert.rejects(manager.operate(id, 'install'), /Restart required/);
    await manager.restart();
    const state = (await manager.connect())[id];
    assert.equal(state.installed, false, JSON.stringify(state));
    assert.equal(await present(folderOf(app)), false);
    assert.equal(await present(paths.LOGS.DISK), false);
    await installed();
  });

  test(app.name + ': a file that is not ours stops the removal and is named', async () => {
    await manager.shell(`touch '${folderOf(app)}/notes'`);
    await uninstall();
    await manager.restart();
    assert.match((await manager.connect())[id].error, /Unknown files left in .*: notes$/);
    await manager.shell(`rm '${folderOf(app)}/notes'`);
    assert.equal((await manager.connect())[id].installed, false);
  });

  test(app.name + ': an app put back by another installer keeps its files', async () => {
    const manifest = paths.managedPath(paths.MANIFEST);
    await installed();
    const text = await manager.shell(`cat '${manifest}'`);
    await uninstall();
    await manager.shell(`cat > '${manifest}'`, text);
    const state = (await manager.connect())[id];
    assert.ok(state.installed && !state.restartRequired, JSON.stringify(state));
    await installed();
  });

  test(app.name + ': a file that arrives damaged is not put in place', async () => {
    const target = paths.managedPath(paths.LIBRARY);
    manager.hooks.before = command => command === `cat '${target}.tmp'` && manager.shell(`echo damaged > '${target}.tmp'`);
    await assert.rejects(manager.operate(id, 'install', ENGINE[id] && { settings: { dids: ENGINE[id] } }), /Read-back mismatch/);
    delete manager.hooks.before;
    assert.equal(await present(target + '.tmp'), false);
    await installed();
  });

  test(app.name + ': an install cut short is repaired by the next one', async () => {
    let writes = 0;
    manager.hooks.before = command => {
      if (command.startsWith('cat > ') && (writes += 1) === 3) manager.drop();
    };
    await assert.rejects(manager.operate(id, 'install', ENGINE[id] && { settings: { dids: ENGINE[id] } }));
    delete manager.hooks.before;
    await manager.restart();
    const state = (await manager.connect())[id];
    assert.ok(!state.error && !state.flags.armed, JSON.stringify(state));
    await installed();
  });
}

test('the lock keeps a second Manager out, and the restart command says when nbt_reset is missing', async () => {
  const lock = '/fs/ram3/mynbt-manager.lock';
  assert.equal(await present(lock), false);
  await manager.shell(`mkdir ${lock}`);
  await assert.rejects(manager.operate(pages[0][0], 'install'), /Another Manager holds the lock/);
  await manager.shell(`rm -r ${lock}`);
  assert.equal((await manager.shell(`(${RESET_COMMAND}); echo $?`)).trim(), '127');
});

// Update all: the check of every installed app after Connect, then one install after the other in the same session
test('several apps are checked and updated one after the other', async () => {
  const several = pages.slice(0, 3);
  const settings = id => ENGINE[id] && { settings: { dids: ENGINE[id] } };
  for (const [id, app] of several) {
    await manager.operate(id, 'install', settings(id));
    await manager.shell(`echo old > '${app.remote({}).paths.managedPath(app.remote({}).paths.LIBRARY)}'`);
  }
  await manager.connect();
  for (const [id] of several) assert.deepEqual(await manager.operate(id, 'check-update'), { current: false });
  for (const [id] of several) await manager.operate(id, 'install', settings(id));
  for (const [id] of several) assert.deepEqual(await manager.operate(id, 'check-update'), { current: true });
});
