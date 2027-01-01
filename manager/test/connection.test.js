// SPDX-License-Identifier: GPL-3.0-only
// the connection screen's own flow: its four screens, what each offers, and what a changed context takes back
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const { createConnection, lockState, isNoUnitError } = require('../src/renderer/connection');

const UNIT = '169.254.199.99';
const ENET = { name: 'Ethernet', address: '169.254.10.20', linkLocal: true };
const OTHER = { name: 'Dock', address: '169.254.30.40', linkLocal: true };
const locked = { huIp: UNIT, vin: '…4567890', debug: 0, port: 'refused', hasSavedRecord: false };
const unlocked = { ...locked, debug: 1, port: 'open' };
const NO_UNIT = 'No ENET gateway (DIAGADR 10) answered. Cable connected and ignition on?';

function setup({ state = locked, answer = true, server = null } = {}) {
  const world = { state, answer, server, adapters: [ENET], calls: [], asked: [], notices: [], busy: false,
    connected: false, password: '' };
  const call = (name, result) => async args => {
    world.calls.push(args?.localAddress ? [name, args.localAddress] : [name]);
    const value = await result();
    if (value instanceof Error) throw value;
    return value;
  };
  const api = {
    adapters: async () => {
      const list = await (world.nextAdapters?.() ?? world.adapters);
      if (list instanceof Error) throw list;
      return list;
    },
    sshState: call('state', () => world.state),
    unlockSsh: call('unlock', () => world.unlock ?? { huIp: UNIT, vin: '…4567890', banner: 'SSH-2.0-x' }),
    restoreSsh: call('restore', () => world.restore ?? { huIp: UNIT, port: 'refused' }),
    forceCloseSsh: call('force-close', () => world.forceClose ?? { huIp: UNIT, port: 'refused' }),
    disconnect: call('disconnect', () => world.disconnect),
    search: call('search', () => world.server),
    searchWifi: call('wifi', () => world.wifi),
    cancelSearch: () => world.calls.push(['cancel']),
  };
  const ui = {
    isBusy: () => world.busy,
    isConnected: () => world.connected,
    begin() { world.busy = true; world.notices = []; },
    end() { world.busy = false; },
    progress() {},
    notice: (...args) => world.notices.push(args),
    clearNotices() { world.notices = []; },
    clearPassword() { world.password = ''; },
    endSession() { world.connected = false; connection.sessionEnded(); },
    changed() {},
    foundOverWifi() { world.overWifi = true; },
  };
  const confirm = async name => {
    world.asked.push(name);
    await world.whileAsking?.();
    return world.answer;
  };
  const connection = createConnection({ api, confirm, ui });
  connection.setDefault(UNIT);
  world.names = () => world.calls.map(([name]) => name);
  world.signIn = () => {
    const options = connection.loginOptions({ user: 'root', password: 'secret' });
    assert.ok(options, 'the screen offers a login');
    world.connected = true;
    connection.sessionStarted(options.host);
    return options;
  };
  return { world, connection, view: connection.view };
}

function type(connection, host, port) {
  connection.edit('host', host);
  connection.edit('port', port);
}

const MOVED = { ...ENET, address: '169.254.10.21' };
const UNREADABLE = new Error('no list');

test('the start screen offers only the choice, asks nothing on its own and cannot sign in', async () => {
  const { world, connection, view } = setup();
  await connection.refreshAdapters();
  assert.equal(view().screen, 'start');
  assert.deepEqual([view().askToOpen, view().login, view().close], [false, false, false]);
  assert.equal(view().status.text, 'Not connected');
  assert.equal(connection.loginOptions({ user: 'root', password: 'x' }), null);
  await connection.check();
  await connection.search();
  await connection.open();
  await connection.close();
  assert.deepEqual(world.calls, []);
});

test('Auto-connect on a locked unit offers Open SSH and no login', async () => {
  const { world, connection, view } = setup();
  await connection.autoConnect();
  assert.equal(view().screen, 'auto-locked');
  assert.deepEqual([view().askToOpen, view().canOpen, view().login, view().close], [true, true, false, false]);
  assert.deepEqual(view().status, { state: 'offline', text: 'Unit locked · ' + UNIT });
  assert.equal(connection.loginOptions({ user: 'root', password: 'x' }), null);
  assert.deepEqual(world.names(), ['state']);   // read-only
});

test('Auto-connect on an unlocked unit signs in with the built-in password and asks for none', async () => {
  const { world, connection, view } = setup({ state: { ...unlocked, huIp: '169.254.44.77' } });
  assert.equal(connection.signsIn(), false);
  await connection.autoConnect();
  assert.equal(view().screen, 'auto-unlocked');
  assert.deepEqual([view().askToOpen, view().login, view().password, connection.signsIn()], [false, true, false, true]);
  assert.deepEqual(view().status, { state: 'connected', text: 'Unit unlocked · 169.254.44.77' });
  assert.deepEqual(connection.loginOptions({ user: 'someone', password: 'x' }),
    { host: '169.254.44.77', port: 22, user: 'root', localAddress: '', builtInPassword: true });
  assert.deepEqual(world.names(), ['state']);
});

test('a confirmed Open SSH signs in by itself after Auto-connect, but not in Manual', async () => {
  const { world, connection, view } = setup();
  await connection.autoConnect();
  assert.equal(connection.signsIn(), false);
  await connection.open();
  assert.deepEqual(world.asked, ['ssh-unlock']);
  assert.deepEqual(world.names(), ['state', 'unlock']);
  assert.equal(view().screen, 'auto-unlocked');
  assert.deepEqual([view().login, view().password, connection.signsIn()], [true, false, true]);

  const manual = setup();
  manual.connection.manual();
  await manual.connection.check();
  await manual.connection.open();
  assert.deepEqual([manual.view().login, manual.view().password, manual.connection.signsIn()], [true, true, false]);
});

test('a refused built-in password brings up the password field until the next Auto-connect', async () => {
  const { world, connection, view } = setup({ state: unlocked });
  await connection.autoConnect();
  connection.loginFailed('No connection to 169.254.199.99:22.');
  assert.deepEqual([view().password, connection.signsIn()], [false, true]);
  connection.loginFailed('Login failed: wrong user or password.');
  assert.equal(world.notices.at(-1)[0], 'Enter the SSH password');
  assert.deepEqual([view().login, view().password, connection.signsIn()], [true, true, false]);
  assert.deepEqual(connection.loginOptions({ user: 'someone', password: 'own' }),
    { host: UNIT, port: 22, user: 'root', password: 'own', localAddress: '' });
  connection.loginFailed('Login failed: wrong user or password.');
  assert.equal(world.notices.at(-1)[1], 'error');
  connection.back();
  await connection.autoConnect();
  assert.deepEqual([view().password, connection.signsIn()], [false, true]);
});

test('a refused Open SSH sends nothing', async () => {
  const { world, connection, view } = setup({ answer: false });
  await connection.autoConnect();
  await connection.open();
  assert.deepEqual(world.names(), ['state']);
  assert.equal(view().screen, 'auto-locked');
});

test('an adapter change while the Open question is up sends nothing and leaves the unit', async () => {
  const { world, connection, view } = setup();
  await connection.autoConnect();
  world.whileAsking = () => { world.adapters = [OTHER]; };
  await connection.open();
  assert.deepEqual(world.names(), ['state']);
  assert.equal(view().screen, 'start');
  assert.equal(world.notices[0][0], 'The network adapters changed');
});

test('an Open SSH that fails partway leaves neither a login nor another Open', async () => {
  const { world, connection, view } = setup();
  await connection.autoConnect();
  world.unlock = new Error('The open sequence failed after it began');
  await connection.open();
  assert.equal(view().screen, 'start');
  assert.deepEqual([view().askToOpen, view().login], [false, false]);
  assert.match(world.notices[0][0], /open sequence failed/);
});

test('a failed or unclear Auto-connect stays on the start screen and says why', async () => {
  const { world, connection, view } = setup({ state: new Error(NO_UNIT) });
  await connection.autoConnect();
  assert.equal(view().screen, 'start');
  assert.equal(world.notices[0][0], NO_UNIT);
  for (const state of [{ ...locked, port: 'unknown' }, { ...locked, debug: 1 }, { ...locked, debug: 0xff }]) {
    world.state = state;
    await connection.autoConnect();
    assert.equal(view().screen, 'start');
    assert.equal(world.notices[0][0], 'SSH state unclear');
  }
  assert.ok(!world.names().includes('unlock'));
});

test('Manual shows the full login and sends what was typed', () => {
  const { connection, view } = setup();
  connection.manual();
  assert.equal(view().screen, 'manual');
  assert.deepEqual([view().login, view().password, view().askToOpen], [true, true, false]);
  assert.equal(connection.signsIn(), false);
  type(connection, ' 169.254.1.2 ', '31');
  assert.deepEqual(connection.loginOptions({ user: 'admin', password: 'x' }),
    { host: '169.254.1.2', port: 31, user: 'admin', password: 'x', localAddress: '' });
});

test('Manual shares the check and Open SSH, then shows the login again', async () => {
  const { world, connection, view } = setup();
  connection.manual();
  await connection.check();
  assert.deepEqual([view().askToOpen, view().canOpen, view().login], [true, true, false]);
  await connection.open();
  assert.deepEqual(world.asked, ['ssh-unlock']);
  assert.equal(view().screen, 'manual');
  assert.deepEqual([view().askToOpen, view().login], [false, true]);
  assert.equal(view().status.text, 'Unit unlocked · ' + UNIT);
});

test('a check never replaces a typed address, and offers no Open for a unit elsewhere', async () => {
  const { world, connection, view } = setup();
  connection.manual();
  type(connection, '169.254.1.2', '22');
  await connection.check();
  assert.equal(view().target.host, '169.254.1.2');
  assert.deepEqual([view().askToOpen, view().canOpen, view().login], [false, false, true]);
  assert.equal(world.notices[0][0], 'The head unit answered at ' + UNIT);
  await connection.open();
  assert.deepEqual(world.names(), ['state']);
});

test('a check keeps a typed port too, but works for a typed address that matches', async () => {
  const { connection, view } = setup();
  connection.manual();
  type(connection, UNIT, '31');
  await connection.check();
  assert.deepEqual([view().target.port, view().askToOpen, view().login], ['31', false, true]);
  type(connection, UNIT, '22');
  assert.equal(view().askToOpen, false);   // an edit drops the earlier answer
  await connection.check();
  assert.equal(view().askToOpen, true);
});

test('the search uses the ENET answer without scanning, and may replace a typed address', async () => {
  const { world, connection, view } = setup({ state: { ...locked, huIp: '169.254.44.77' } });
  connection.manual();
  type(connection, '169.254.1.2', '31');
  world.password = 'typed';
  await connection.search();
  assert.deepEqual(world.names(), ['state']);
  assert.deepEqual([view().target.host, view().target.port], ['169.254.44.77', '22']);
  assert.equal(view().askToOpen, true);
  assert.equal(world.password, '');
});

test('with no ENET answer the search scans, and its result allows a login but never an Open', async () => {
  const { world, connection, view } = setup({ state: new Error(NO_UNIT),
    server: { host: '169.254.44.88', port: 31, localAddress: ENET.address } });
  connection.manual();
  await connection.search();
  assert.deepEqual(world.names(), ['state', 'wifi', 'search']);
  assert.deepEqual([view().target.host, view().target.port, view().adapter], ['169.254.44.88', '31', ENET.address]);
  assert.deepEqual([view().login, view().askToOpen], [true, false]);
  assert.equal(view().status.text, 'SSH server found · 169.254.44.88:31');
  assert.equal(view().searching, false);
});

test('two gateways are reported instead of scanned past', async () => {
  const { world, connection } = setup({ state: new Error('More than one ENET gateway answered (a, b).') });
  connection.manual();
  await connection.search();
  assert.deepEqual(world.names(), ['state']);
  assert.match(world.notices[0][0], /More than one/);
});

test('a stopped search keeps nothing it found', async () => {
  const { world, connection, view } = setup();
  const pending = Promise.withResolvers();
  world.state = pending.promise;
  connection.manual();
  const running = connection.search();
  assert.equal(view().searching, true);
  await new Promise(resolve => setImmediate(resolve));
  await connection.search();
  pending.resolve(unlocked);
  await running;
  assert.deepEqual(world.names(), ['state', 'cancel']);
  assert.equal(view().status.text, 'Not connected');
  assert.deepEqual([world.busy, view().searching], [false, false]);
});

test('a found address is taken back by a failed search, a failed check and an adapter change', async () => {
  const found = { ...unlocked, huIp: '169.254.44.77' };
  const changes = {
    search: async ({ world, connection }) => { world.state = new Error(NO_UNIT); await connection.search(); },
    check: async ({ world, connection }) => { world.state = new Error(NO_UNIT); await connection.check(); },
    adapter: async ({ connection }) => connection.selectAdapter(ENET.address),
    rebind: async ({ world, connection }) => { world.adapters = [OTHER]; await connection.refreshAdapters(); },
    back: async ({ connection }) => { connection.back(); connection.manual(); },
  };
  for (const [name, change] of Object.entries(changes)) {
    const context = setup({ state: found });
    context.connection.manual();
    await context.connection.search();
    assert.equal(context.view().target.host, '169.254.44.77', name);
    context.world.password = 'typed';
    await change(context);
    assert.equal(context.view().target.host, UNIT, name);
    assert.equal(context.view().status.text, 'Not connected', name);
    assert.equal(context.world.password, '', name);
  }
});

test('a scanned address and port do not survive an adapter change', async () => {
  const { connection, view } = setup({ state: new Error(NO_UNIT), server: { host: '169.254.44.88', port: 31 } });
  connection.manual();
  await connection.search();
  connection.selectAdapter(ENET.address);
  assert.deepEqual([view().target.host, view().target.port], [UNIT, '22']);
});

test('a typed address survives an adapter change and a failed search', async () => {
  const { world, connection, view } = setup({ state: new Error(NO_UNIT) });
  connection.manual();
  type(connection, '169.254.1.2', '31');
  world.adapters = [ENET, OTHER];
  await connection.refreshAdapters();
  await connection.search();
  assert.deepEqual([view().target.host, view().target.port], ['169.254.1.2', '31']);
});

test('an unchanged adapter list keeps the unit; a changed set under Automatic drops it', async () => {
  const { world, connection, view } = setup({ state: unlocked });
  await connection.autoConnect();
  world.adapters = [{ ...ENET }];
  await connection.refreshAdapters();
  assert.equal(view().screen, 'auto-unlocked');
  world.adapters = [OTHER];
  await connection.refreshAdapters();
  assert.equal(view().screen, 'start');
  assert.equal(connection.loginOptions({ user: 'root', password: 'x' }), null);
});

test('Close SSH appears only once connected, and only with a saved original state', async () => {
  const { world, connection, view } = setup({ state: { ...unlocked, hasSavedRecord: true } });
  await connection.autoConnect();
  assert.equal(view().close, false);
  await connection.close();
  assert.deepEqual(world.asked, []);
  world.signIn();
  assert.deepEqual([view().screen, view().close, view().canClose], ['connected', true, true]);

  const without = setup({ state: unlocked });
  await without.connection.autoConnect();
  without.world.signIn();
  assert.equal(without.view().close, false);
});

test('Close SSH follows an Open made here, but not one that found the unit already open', async () => {
  for (const [unlock, offered] of [[undefined, true], [{ huIp: UNIT, alreadyOpen: true }, false]]) {
    const { world, connection, view } = setup();
    world.unlock = unlock;
    connection.manual();
    await connection.check();
    await connection.open();
    world.signIn();
    assert.equal(view().close, offered);
  }
});

test('Close SSH is not offered on a session with another address than the checked unit', async () => {
  const { world, connection, view } = setup({ state: { ...unlocked, hasSavedRecord: true } });
  connection.manual();
  type(connection, '169.254.1.2', '22');
  await connection.check();
  world.signIn();
  assert.equal(view().close, false);
});

const openElsewhere = { ...unlocked, forceClose: 'tok-1' };   // unlocked, no record, a force-close token from the check

test('Auto-connect on an unlocked unit with no record offers a forced Close SSH beside the login', async () => {
  const { connection, view } = setup({ state: openElsewhere });
  await connection.autoConnect();
  assert.equal(view().screen, 'auto-unlocked');
  assert.deepEqual([view().forceClose, view().canForceClose, view().login], [true, true, true]);
});

test('a forced Close SSH is offered in manual mode only for a matching typed address', async () => {
  const { connection, view } = setup({ state: openElsewhere });
  connection.manual();
  type(connection, '169.254.1.2', '22');   // a different address than the checked unit
  await connection.check();
  assert.equal(view().forceClose, false);   // the form points elsewhere, so no action is offered
  type(connection, UNIT, '22');
  await connection.check();
  assert.equal(view().forceClose, true);     // the form now matches the checked unit
});

test('a forced Close SSH is never offered once connected', async () => {
  const { world, connection, view } = setup({ state: openElsewhere });
  await connection.autoConnect();
  assert.equal(view().forceClose, true);
  world.signIn();
  assert.equal(view().forceClose, false);   // connected: no force-close, and with no record no Close either
});

test('a forced Close SSH sends the check token, then returns to the start', async () => {
  const { world, connection, view } = setup({ state: openElsewhere });
  await connection.autoConnect();
  world.calls = [];
  await connection.forceClose();
  assert.deepEqual(world.names(), ['force-close']);
  assert.deepEqual(world.asked, []);   // consent is a native prompt in the main process, not an in-app dialog
  assert.equal(view().screen, 'start');
  assert.equal(world.notices[0][0], 'SSH is closed');
});

test('a forced Close SSH cancelled at the native prompt changes nothing', async () => {
  const { world, connection, view } = setup({ state: openElsewhere });
  await connection.autoConnect();
  world.forceClose = { cancelled: true };
  world.calls = [];
  await connection.forceClose();
  assert.deepEqual(world.names(), ['force-close']);
  assert.equal(view().screen, 'auto-unlocked');   // still on the unit, nothing closed
  assert.deepEqual(world.notices, []);
});

async function connectedWithRecord() {
  const context = setup({ state: { ...unlocked, hasSavedRecord: true } });
  await context.connection.autoConnect();
  context.world.signIn();
  context.world.calls = [];
  return context;
}

test('a confirmed Close SSH ends the session first, then closes and returns to the start', async () => {
  const { world, connection, view } = await connectedWithRecord();
  await connection.close();
  assert.deepEqual(world.asked, ['ssh-restore']);
  assert.deepEqual(world.names(), ['disconnect', 'restore']);
  assert.equal(world.connected, false);
  assert.equal(view().screen, 'start');
  assert.equal(world.notices[0][0], 'SSH is closed');
});

test('a refused Close SSH, or a session lost while asking, sends nothing', async () => {
  const refused = await connectedWithRecord();
  refused.world.answer = false;
  await refused.connection.close();
  assert.deepEqual(refused.world.calls, []);
  assert.equal(refused.world.connected, true);

  const lost = await connectedWithRecord();
  lost.world.whileAsking = () => { lost.world.connected = false; lost.connection.sessionEnded(); };
  await lost.connection.close();
  assert.deepEqual(lost.world.calls, []);
});

test('Close SSH stops when the session cannot be ended, and reports a close that failed', async () => {
  const stuck = await connectedWithRecord();
  stuck.world.disconnect = new Error('Another operation is in progress.');
  await stuck.connection.close();
  assert.deepEqual(stuck.world.names(), ['disconnect']);
  assert.equal(stuck.view().close, true);

  const failed = await connectedWithRecord();
  failed.world.restore = new Error('The close attempt could not be verified');
  await failed.connection.close();
  assert.equal(failed.view().screen, 'start');
  assert.match(failed.world.notices[0][0], /could not be verified/);
});

test('the end of a session takes back a found address and returns to the start', async () => {
  const { world, connection, view } = setup({ state: { ...unlocked, huIp: '169.254.44.77' } });
  connection.manual();
  await connection.search();
  world.signIn();
  assert.equal(view().status.text, 'Connected · 169.254.44.77');
  world.connected = false;
  connection.sessionEnded();
  assert.equal(view().screen, 'start');
  assert.equal(view().target.host, UNIT);
});

test('Open SSH is not sent when the adapters cannot be read after the question, and can be tried again', async () => {
  for (const screen of ['auto', 'manual']) {
    const { world, connection, view } = setup();
    if (screen === 'manual') connection.manual();
    await (screen === 'manual' ? connection.check() : connection.autoConnect());
    world.whileAsking = () => { world.adapters = UNREADABLE; };
    await connection.open();
    assert.deepEqual(world.names(), ['state'], screen);
    assert.equal(world.notices.at(-1)[0], 'Could not read the network adapters.');
    assert.equal(world.busy, false);
    world.whileAsking = () => { world.adapters = [ENET]; };
    await connection.open();
    assert.deepEqual(world.names(), ['state', 'unlock'], screen);
    assert.equal(view().login, true);
  }
});

test('a found unit is not signed in to through changed or unreadable adapters', async () => {
  const { world, connection, view } = setup({ state: unlocked });
  await connection.autoConnect();
  assert.equal(await connection.confirmLogin(), true);
  world.adapters = UNREADABLE;
  assert.equal(await connection.confirmLogin(), false);
  assert.equal(view().screen, 'auto-unlocked');
  world.adapters = [MOVED];
  assert.equal(await connection.confirmLogin(), false);
  assert.equal(view().screen, 'start');
  assert.equal(world.notices.at(-1)[0], 'The network adapters changed');
});

test('a scanned address is checked the same way before a login, a typed one needs no check', async () => {
  const { world, connection, view } = setup({ state: new Error(NO_UNIT),
    server: { host: '169.254.44.88', port: 31, localAddress: ENET.address } });
  connection.manual();
  await connection.search();
  connection.edit('port', '22');   // the address is still the scanned one
  world.adapters = [MOVED];
  assert.equal(await connection.confirmLogin(), false);
  assert.equal(view().target.host, UNIT);
  type(connection, '169.254.1.2', '22');
  world.adapters = UNREADABLE;
  assert.equal(await connection.confirmLogin(), true);
});

test('Close SSH keeps the session when the adapters changed or cannot be read', async () => {
  for (const adapters of [[MOVED], UNREADABLE]) {
    const { world, connection, view } = await connectedWithRecord();
    world.whileAsking = () => { world.adapters = adapters; };
    await connection.close();
    assert.deepEqual(world.calls, []);
    assert.deepEqual([world.connected, view().screen, world.busy], [true, 'connected', false]);
    assert.equal(world.notices.length, 1);
    world.whileAsking = () => { world.adapters = [ENET]; };
    await connection.close();
    assert.deepEqual(world.names(), ['disconnect', 'restore']);
  }
});

test('an operation that started while the question was up stops Open and Close', async () => {
  const locked = setup();
  await locked.connection.autoConnect();
  locked.world.calls = [];
  for (const [{ world, connection }, act] of [[locked, 'open'], [await connectedWithRecord(), 'close']]) {
    world.whileAsking = () => { world.busy = true; };
    await connection[act]();
    assert.deepEqual([world.asked.length, world.calls, world.busy], [1, [], true], act);
  }
});

test('a session lost during the last adapter read stops Close SSH', async () => {
  const { world, connection } = await connectedWithRecord();
  world.nextAdapters = () => {
    world.connected = false;
    connection.sessionEnded();
    return [ENET];
  };
  await connection.close();
  assert.deepEqual(world.calls, []);
});

test('a check needs a readable adapter list, since its answer is tied to one', async () => {
  const { world, connection, view } = setup();
  world.adapters = UNREADABLE;
  await connection.autoConnect();
  assert.deepEqual([world.calls, view().screen], [[], 'start']);
});

test('a port typed next to a found address stays, the address does not', async () => {
  const sources = {
    unit: { state: { ...unlocked, huIp: '169.254.44.77' } },
    scan: { state: new Error(NO_UNIT), server: { host: '169.254.44.77', port: 22, localAddress: ENET.address } },
  };
  const changes = {
    back: async ({ connection }) => { connection.back(); connection.manual(); },
    adapter: async ({ connection, view }) => connection.selectAdapter(view().adapter ? '' : ENET.address),
    search: async ({ world, connection }) => {
      Object.assign(world, { state: new Error(NO_UNIT), server: null });
      await connection.search();
    },
    session: async ({ world, connection }) => {
      world.signIn();
      world.connected = false;
      connection.sessionEnded();
    },
  };
  for (const [source, options] of Object.entries(sources)) {
    for (const [name, change] of Object.entries(changes)) {
      const context = setup(options);
      context.connection.manual();
      await context.connection.search();
      context.connection.edit('port', '31');
      assert.deepEqual([context.view().target.host, context.view().target.port], ['169.254.44.77', '31']);
      await change(context);
      assert.deepEqual([context.view().target.host, context.view().target.port], [UNIT, '31'], source + ' ' + name);
    }
  }
});

test('a scanned port does not stay with an address typed over the scanned one', async () => {
  const { connection, view } = setup({ state: new Error(NO_UNIT),
    server: { host: '169.254.44.88', port: 31, localAddress: ENET.address } });
  connection.manual();
  await connection.search();
  connection.edit('host', '169.254.1.2');
  connection.selectAdapter('');
  assert.deepEqual([view().target.host, view().target.port], ['169.254.1.2', '22']);
});

// a search whose scan has answered and whose last adapter read is still pending
async function scanAnswered() {
  const context = setup({ state: new Error(NO_UNIT),
    server: { host: '169.254.44.88', port: 31, localAddress: ENET.address } });
  const { world, connection } = context;
  connection.manual();
  type(connection, '169.254.1.2', '23');
  const last = Promise.withResolvers();
  let reads = 0;
  world.nextAdapters = () => (++reads === 2 ? last.promise : world.adapters);
  const running = connection.search();
  await new Promise(resolve => setImmediate(resolve));
  assert.equal(reads, 2);
  return { ...context, last, running };
}

test('Stop during the last adapter read discards the scan result', async () => {
  const { world, connection, view, last, running } = await scanAnswered();
  await connection.search();
  last.resolve([ENET]);
  await running;
  assert.deepEqual([view().target.host, view().target.port, view().adapter], ['169.254.1.2', '23', '']);
  assert.equal(view().status.text, 'Not connected');
  assert.deepEqual(world.notices, []);
});

test('a scan result is discarded when its adapter is gone or the list cannot be read', async () => {
  for (const [list, notice] of [[[MOVED], 'The network adapters changed'], [[], 'The network adapters changed'],
    [UNREADABLE, 'Could not read the network adapters.']]) {
    const { world, view, last, running } = await scanAnswered();
    last.resolve(list);
    await running;
    assert.deepEqual([view().target.host, view().target.port, view().adapter], ['169.254.1.2', '23', '']);
    assert.equal(view().status.text, 'Not connected');
    assert.equal(world.notices.at(-1)[0], notice);
  }
});

test('a scan result stays valid when only another adapter appeared', async () => {
  const { view, last, running } = await scanAnswered();
  last.resolve([ENET, OTHER]);
  await running;
  assert.deepEqual([view().target.host, view().target.port, view().adapter], ['169.254.44.88', '31', ENET.address]);
});

test('a login error shows as a plain notice', () => {
  const { world, connection } = setup();
  for (const message of ['Login failed: wrong user or password.', 'No connection to 169.254.199.99:22.']) {
    connection.loginFailed(message);
    assert.equal(world.notices.at(-1)[0], message);
    assert.equal(world.notices.at(-1)[1], 'error');
  }
});

test('nothing starts while another operation runs', async () => {
  const { world, connection, view } = setup();
  await connection.autoConnect();
  world.busy = true;
  world.calls = [];
  await connection.open();
  connection.back();
  connection.selectAdapter(ENET.address);
  assert.deepEqual([world.calls, world.asked, view().screen, view().adapter], [[], [], 'auto-locked', '']);
});

test('only debug off with a refused port counts as locked', () => {
  assert.equal(lockState({ port: 'refused', debug: 0 }), 'locked');
  assert.equal(lockState({ port: 'open', debug: 0 }), 'unlocked');
  for (const state of [{ port: 'unknown', debug: 0 }, { port: 'refused', debug: 1 }, { port: 'refused', debug: 0xff }]) {
    assert.equal(lockState(state), 'unclear');
  }
});

test('only a silent gateway counts as no unit', () => {
  assert.equal(isNoUnitError(NO_UNIT), true);
  assert.equal(isNoUnitError('More than one ENET gateway answered (a, b).'), false);
  assert.equal(isNoUnitError('That network adapter is no longer there. Choose it again.'), false);
});

test('the window has every element the script looks up, and none of the removed controls', () => {
  const read = name => readFileSync(join(__dirname, '../src/renderer', name), 'utf8');
  const [html, script] = [read('index.html'), read('app.js')];
  const ids = [...html.matchAll(/\bid="([^"]+)"/g)].map(([, id]) => id);
  assert.equal(new Set(ids).size, ids.length, 'ids are unique');
  for (const [, id] of script.matchAll(/byId\('([^']+)'\)/g)) assert.ok(ids.includes(id), id);
  for (const name of ['slot', 'uninstall', 'restart', 'ssh-unlock', 'ssh-restore']) {
    for (const part of ['-confirm', '-cancel', '-confirm-button']) assert.ok(ids.includes(name + part), name + part);
  }
  for (const id of ['saved-host-key', 'check-access', 'ssh-access']) assert.ok(!ids.includes(id), id);
});

test('a remembered login fills Manual and stays through a check and a disconnect', async () => {
  const { world, connection, view } = setup({ state: unlocked });
  connection.remember({ host: '192.168.16.149', port: 8000 });
  connection.manual();
  assert.deepEqual([view().target.host, view().target.port], ['192.168.16.149', '8000']);
  await connection.check();
  assert.deepEqual([view().target.host, view().target.port], ['192.168.16.149', '8000']);
  assert.equal(world.signIn().port, 8000);
  world.connected = false;
  connection.sessionEnded();
  connection.manual();
  assert.deepEqual([view().target.host, view().target.port], ['192.168.16.149', '8000']);
});

test('Auto-connect does not use a remembered login', async () => {
  const { connection } = setup({ state: unlocked });
  connection.remember({ host: '192.168.16.149', port: 8000 });
  await connection.autoConnect();
  const { host, port } = connection.loginOptions({ user: 'admin', password: '' });
  assert.deepEqual([host, port], [UNIT, 22]);
});

const WIFI = { name: 'Wi-Fi', address: '192.168.16.183', linkLocal: false };
const CAR = { host: '192.168.16.149', port: 8000, banner: 'SSH-2.0-dropbear', localAddress: WIFI.address };

test('Auto-connect without an ENET answer fills in the head unit that it finds over Wi-Fi', async () => {
  const { world, connection, view } = setup({ state: new Error(NO_UNIT) });
  world.adapters = [WIFI];
  world.wifi = CAR;
  await connection.autoConnect();
  assert.deepEqual(world.names(), ['state', 'wifi']);
  assert.deepEqual([view().screen, view().login, view().password, connection.signsIn()], ['manual', true, true, false]);
  assert.equal(world.overWifi, true);
  assert.deepEqual(connection.loginOptions({ user: 'admin', password: 'own' }),
    { host: CAR.host, port: 8000, user: 'admin', password: 'own', localAddress: WIFI.address });
});

test('Auto-connect says what to check when neither ENET nor Wi-Fi answers', async () => {
  const { world, connection, view } = setup({ state: new Error(NO_UNIT) });
  await connection.autoConnect();
  assert.equal(world.notices.at(-1)[0], NO_UNIT);
  world.wifi = null;
  await connection.autoConnect();
  assert.equal(world.notices.at(-1)[0], 'No head unit over Wi-Fi or ENET.');
  assert.equal(view().screen, 'start');
});

test('another ENET error does not start a search over Wi-Fi', async () => {
  const { world, connection } = setup({ state: new Error('More than one ENET gateway answered (a, b).') });
  await connection.autoConnect();
  assert.deepEqual(world.names(), ['state']);
});

test('the last login comes back when a found address is given up', async () => {
  const { world, connection, view } = setup({ state: new Error(NO_UNIT) });
  world.adapters = [WIFI];
  world.wifi = CAR;
  connection.remember({ host: '192.168.105.1', port: 8000 });
  await connection.autoConnect();
  assert.equal(view().target.host, CAR.host);
  connection.back();
  assert.deepEqual([view().target.host, view().target.port], ['192.168.105.1', '8000']);
});
