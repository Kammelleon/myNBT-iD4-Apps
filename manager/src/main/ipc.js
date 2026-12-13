// SPDX-License-Identifier: GPL-3.0-only
const { withMirror, applyMirror } = require('#nbt/phone/mirror');
const { BrowserWindow, dialog, ipcMain } = require('electron');
const { join } = require('node:path');
const { DEFAULT_HOST, connect } = require('#nbt/ssh');
const { discover, isLinkLocal, listAdapters } = require('#nbt/discover');
const { InstallError } = require('#nbt/errors');
const { DISCLAIMER_CHECKS, consentStore } = require('./consent');
const { discoverApps } = require('./apps');
const { checkPageUpdate } = require('#nbt/page-update');
const { exclusive, removal } = require('#nbt/operations');
const { restartHeadUnit } = require('#nbt/restart');

function registerHandlers({ root, payload, userData, apps = discoverApps(root), connectHeadUnit = connect,
  findHeadUnit = discover, adapters = listAdapters, restart = restartHeadUnit, lock = exclusive, manage = removal }) {
  const consent = consentStore(userData);
  let transport;
  let transportFrom;
  let busy = false;
  let search;

  function handle(channel, action, exclusive = false) {
    ipcMain.handle(channel, async (event, args) => {
      if (event.senderFrame !== event.sender.mainFrame) return { error: 'Invalid installer request.' };
      if (exclusive && busy) return { error: 'Another operation is in progress.' };
      if (exclusive) busy = true;
      const send = (name, data) => {
        if (!event.sender.isDestroyed()) event.sender.send(name, data);
      };
      const log = line => send('installer:log', line);
      try {
        return { value: await action(args, { log, send, event }) };
      } catch (error) {
        log('Error: ' + error.message);
        return { error: error.message };
      } finally {
        if (exclusive) busy = false;
      }
    });
  }


  handle('installer:initialize', async () => ({
    consent: await consent.read(),
    version: require(join(root, 'package.json')).version,
    host: DEFAULT_HOST,
    apps: [...apps.values()].map(({ id, name, description, image, engine, controlUnit, settingsFields, fileCount,
      payloadFolder, packageNote, restartNote }) => ({
      id, name, description, image, engine, controlUnit, settingsFields, payloadFolder, packageNote, restartNote,
      fileCount: typeof fileCount === 'function' ? fileCount(join(payload, payloadFolder ?? id)) : fileCount,
    })),
  }));

  // an adapter chosen in the window must still be one of the PC's adapters; none means automatic
  function adapterAddress(localAddress) {
    if (localAddress === undefined || localAddress === null || localAddress === '') return undefined;
    if (!adapters().some(({ address }) => address === localAddress)) {
      throw new InstallError('That network adapter is no longer there. Choose it again.');
    }
    return localAddress;
  }

  handle('installer:adapters', async () => adapters());

  handle('installer:search', async ({ localAddress } = {}, { log, send }) => {
    const from = adapterAddress(localAddress);
    search = new AbortController();
    try {
      return await findHeadUnit({ signal: search.signal, log, localAddress: from,
        onProgress: progress => send('installer:search-progress', progress) });
    } finally {
      search = null;
    }
  }, true);

  handle('installer:search-cancel', async () => search?.abort());

  handle('installer:disconnect', async (_args, { log }) => {
    const session = transport;
    transport = null;
    session?.close();
    if (session) log('Disconnected from the head unit.');
  }, true);

  handle('installer:restart', async (_args, { log }) => {
    const session = transport;
    if (!session) throw new InstallError('Connect to the head unit first.');
    await lock(session, () => {
      if (transport !== session) throw new InstallError('Restart not confirmed. Connection lost.');
      return restart(session, transportFrom, log);
    }, log);
    // the head unit goes down now; close the session so its loss is not reported as an error
    if (transport === session) transport = null;
    session.close();
  }, true);

  handle('installer:consent', async ({ checks }) => {
    if (checks !== DISCLAIMER_CHECKS) throw new InstallError('Tick all the boxes first.');
    await consent.accept();
  });

  handle('installer:connect', async ({ host, port, user, password, localAddress }, { log, send }) => {
    if (typeof host !== 'string' || !host.trim() || !Number.isInteger(port) || port < 1 || port > 65535 ||
        typeof user !== 'string' || !user.trim() || typeof password !== 'string') {
      throw new InstallError('Fill in the address, the port (1 to 65535) and the user.');
    }
    // automatic: a head unit on the ENET link is reached from the PC's only 169.254 adapter, if there is just one
    let from = adapterAddress(localAddress);
    const linked = adapters().filter(adapter => adapter.linkLocal);
    if (from === undefined && isLinkLocal(host.trim()) && linked.length === 1) from = linked[0].address;
    transport?.close();
    transport = null;
    const session = await connectHeadUnit({ host: host.trim(), port, user: user.trim(), password, localAddress: from }, log, () => {
      if (session !== transport) return;
      transport = null;
      send('installer:disconnected');
    });
    transport = session;
    transportFrom = from;
    const states = [];
    const packages = new Map();
    for (const [id, app] of apps) {
      const key = app.payloadFolder ?? id;
      if (packages.has(key)) {
        states.push([id, packages.get(key)]);
        continue;
      }
      let state;
      try {
        const remote = app.remote(session);
        state = await manage(app, remote, log).status();
        if (app.payloadFolder === 'phone') state = await withMirror(remote, state);
      } catch (error) {
        if (transport !== session) throw new InstallError('SSH error: Connection lost.');
        log('Error: ' + error.message);
        state = { error: error.message };
      }
      packages.set(key, state);
      states.push([id, state]);
    }
    if (transport !== session) throw new InstallError('SSH error: Connection lost.');
    return Object.fromEntries(states);
  }, true);

  handle('installer:operate', async ({ id, operation, settings, mirror }, { log, send, event }) => {
    const app = apps.get(id);
    if (!app || !transport) throw new InstallError('Connect to the head unit first.');
    const nbt = app.remote(transport);
    const manager = manage(app, nbt, log);
    if (['install', 'uninstall', 'mirror'].includes(operation)) {
      if (!await consent.read()) throw new InstallError('Accept the disclaimer first.');
    }
    switch (operation) {
      case 'install': {
        send('installer:progress', { step: 'connect' });
        const { providers, files } = await app.loadPayload(join(payload, app.payloadFolder ?? id), true);
        return manager.write(operation, () => app.install(nbt, providers, files, log, (step, copied) =>
          send('installer:progress', { step, copied }), app.payloadFolder === 'phone' ? { mirror } : settings));
      }
      case 'uninstall': {
        send('installer:progress', { step: 'connect' });
        send('installer:progress', { step: 'remove' });
        return manager.write(operation);
      }
      case 'status':
        return app.payloadFolder === 'phone' ? withMirror(nbt, await manager.status()) : manager.status();
      case 'mirror': {
        if (app.payloadFolder !== 'phone') throw new InstallError('Unknown installer operation.');
        await manager.write(operation, () => (app.applyMirror ?? applyMirror)(nbt, mirror, log));
        return withMirror(nbt, await app.status(nbt, log));
      }
      case 'check-update': {
        const bundle = await app.loadPayload(join(payload, app.payloadFolder ?? id), true);
        const result = app.checkUpdate ? await app.checkUpdate(nbt, bundle, log) : await checkPageUpdate(nbt, bundle.files);
        log(app.name + (result.current ? ' is up to date.' : ': a different version is available.'));
        return result;
      }
      case 'logs': {
        const selection = await dialog.showOpenDialog(BrowserWindow.fromWebContents(event.sender), {
          title: 'Save logs',
          properties: ['openDirectory', 'createDirectory'],
        });
        if (selection.canceled) return { canceled: true };
        return app.saveLogs(nbt, selection.filePaths[0], log);
      }
      default:
        throw new InstallError('Unknown installer operation.');
    }
  }, true);

  return { isBusy: () => busy };
}

module.exports = { registerHandlers };
