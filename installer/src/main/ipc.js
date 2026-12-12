// SPDX-License-Identifier: GPL-3.0-only
const { BrowserWindow, dialog, ipcMain } = require('electron');
const { join } = require('node:path');
const { DEFAULT_HOST, connect } = require('#nbt/ssh');
const { discover, isLinkLocal, listAdapters } = require('#nbt/discover');
const { InstallError } = require('#nbt/errors');
const { consentStore } = require('./consent');
const { discoverPlugins } = require('./plugins');

function registerHandlers({ root, payload, userData, plugins = discoverPlugins(root), connectHeadUnit = connect,
  findHeadUnit = discover, adapters = listAdapters }) {
  const consent = consentStore(userData);
  let transport;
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
    version: require(join(root, 'package.json')).version.split('.').slice(0, 2).join('.'),
    host: DEFAULT_HOST,
    plugins: [...plugins.values()].map(({ id, name, description, image, fileCount, readerDurations }) =>
      ({ id, name, description, image, fileCount, readerDurations })),
  }));

  // an adapter chosen in the window must still be one of the PC's adapters; none means automatic
  function adapterAddress(localAddress) {
    if (localAddress === undefined || localAddress === null || localAddress === '') return undefined;
    if (!adapters().some(({ address }) => address === localAddress)) {
      throw new InstallError('That network adapter is gone. Pick the adapter again.');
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

  handle('installer:consent', async ({ understands, acceptsRisk }) => {
    if (understands !== true || acceptsRisk !== true) throw new InstallError('Both confirmations are required.');
    await consent.accept();
  });

  handle('installer:connect', async ({ host, port, user, password, localAddress }, { log, send }) => {
    if (typeof host !== 'string' || !host.trim() || !Number.isInteger(port) || port < 1 || port > 65535 ||
        typeof user !== 'string' || !user.trim() || typeof password !== 'string') {
      throw new InstallError('Enter a host, a port from 1 to 65535 and a user.');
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
    const states = [];
    for (const [id, plugin] of plugins) {
      try {
        states.push([id, await plugin.status(plugin.remote(session), log)]);
      } catch (error) {
        if (transport !== session) throw new InstallError('SSH error: Connection lost.');
        log('Error: ' + error.message);
        states.push([id, { error: error.message }]);
      }
    }
    if (transport !== session) throw new InstallError('SSH error: Connection lost.');
    return Object.fromEntries(states);
  }, true);

  handle('installer:operate', async ({ id, operation, level, seconds }, { log, send, event }) => {
    const plugin = plugins.get(id);
    if (!plugin || !transport) throw new InstallError('Connect to the head unit first.');
    const nbt = plugin.remote(transport);
    if (operation === 'install' || operation === 'uninstall') {
      if (!await consent.read()) throw new InstallError('Accept the disclaimer before changing the head unit.');
    }
    switch (operation) {
      case 'install': {
        send('installer:progress', { step: 'connect' });
        const { providers, files } = await plugin.loadPayload(join(payload, id), true);
        return plugin.install(nbt, providers, files, log, (step, copied) =>
          send('installer:progress', { step, copied }));
      }
      case 'check': {
        const { providers } = await plugin.loadPayload(join(payload, id));
        return plugin.check(nbt, providers, log);
      }
      case 'uninstall':
        return plugin.uninstall(nbt, log);
      case 'status':
        return plugin.status(nbt, log);
      case 'speed':
        return plugin.setSpeed(nbt, level, log);
      case 'logs':
      case 'boost-once':
      case 'boost-run': {
        if (operation === 'boost-run' && !plugin.readerDurations?.includes(seconds)) {
          throw new InstallError('Choose a supported boost reader duration.');
        }
        const selection = await dialog.showOpenDialog(BrowserWindow.fromWebContents(event.sender), {
          title: operation === 'logs' ? 'Save logs' : 'Save boost reading',
          properties: ['openDirectory', 'createDirectory'],
        });
        if (selection.canceled) return { canceled: true };
        const [output] = selection.filePaths;
        if (operation === 'logs') return plugin.saveLogs(nbt, output, log);
        return plugin.runReader(nbt, output, operation === 'boost-run' ? seconds : null, log);
      }
      default:
        throw new InstallError('Unknown installer operation.');
    }
  }, true);
}

module.exports = { registerHandlers };
