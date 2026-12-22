// SPDX-License-Identifier: GPL-3.0-only
const { mkdir } = require('node:fs/promises');
const { ipcMain, net, shell } = require('electron');
const { join } = require('node:path');
const { DEFAULT_HOST, connect } = require('#nbt/ssh');
const { discover, isLinkLocal, listAdapters } = require('#nbt/discover');
const { InstallError } = require('#nbt/errors');
const { DISCLAIMER_CHECKS, consentStore } = require('./consent');
const { discoverApps } = require('./apps');
const { checkPageUpdate } = require('#nbt/page-update');
const { chosenStyle, styleFolder } = require('#nbt/style-choice');
const { exclusive, removal } = require('#nbt/operations');
const { restartHeadUnit } = require('#nbt/restart');
const { identify } = require('#nbt/identify');
const { choices, profilesFor, suggestions } = require('#nbt/profiles');
const { releaseStore } = require('./releases');
const { silent } = require('./session-log');
const { downloadLogs } = require('./download-logs');
const { RELEASES_PAGE } = require('./updater');

const pick = (object, keys) => Object.fromEntries(keys.map(key => [key, object[key]]));

function registerHandlers({ root, payload, userData, apps = discoverApps(root), connectHeadUnit = connect,
  findHeadUnit = discover, adapters = listAdapters, restart = restartHeadUnit, lock = exclusive, manage = removal,
  identifyUnits = identify,
  downloads = releaseStore({ folder: join(userData, 'packages'), fetch: (url, options) => net.fetch(url, options) }),
  updates = null, quit = () => {}, journal = silent }) {
  const consent = consentStore(userData);
  const logs = journal.folder ?? join(userData, 'logs');
  let transport;
  let transportFrom;
  let busy = false;
  let handingOver = false;
  let search;

  function handle(channel, action, exclusive = false) {
    ipcMain.handle(channel, async (event, args) => {
      if (event.senderFrame !== event.sender.mainFrame) return { error: 'Invalid installer request.' };
      if (exclusive && busy) return { error: 'Another operation is in progress.' };
      if (exclusive) busy = true;
      const send = (name, data) => {
        if (!event.sender.isDestroyed()) event.sender.send(name, data);
      };
      const log = line => {
        journal.write(line);
        send('installer:log', line);
      };
      const started = Date.now();
      const { password, ...shown } = args !== null && typeof args === 'object' ? args : { value: args };
      journal.write(`> ${channel.replace('installer:', '')} ${JSON.stringify(shown)}`);
      try {
        const value = await action(args, { log, send, event });
        journal.write(`< ${channel.replace('installer:', '')} done in ${Date.now() - started} ms`);
        return { value };
      } catch (error) {
        journal.failure(`< ${channel.replace('installer:', '')} failed after ${Date.now() - started} ms`, error);
        send('installer:log', 'Error: ' + error.message);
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
    apps: [...apps.values()].map(app => ({
      ...pick(app, ['id', 'name', 'description', 'image', 'engine', 'controlUnit', 'settingsFields', 'settingsTitle', 'settingsNote', 'payloadFolder',
        'authors', 'project', 'updated', 'releases', 'styles']),
      profileChoices: choices(app),
      fileCount: typeof app.fileCount === 'function' ? app.fileCount(join(payload, app.payloadFolder ?? app.id)) : app.fileCount,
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

  // only the Manager's releases, an app's project page and its authors' GitHub profiles open, in the PC's browser
  handle('installer:open-link', async url => {
    const known = url === RELEASES_PAGE || [...apps.values()].some(app => app.project === url ||
      app.authors?.some(author => 'https://github.com/' + author.github === url));
    if (!known) throw new InstallError('Unknown link.');
    await shell.openExternal(url);
  });

  // the first call of a new version also tells the old one that this window works; null without an updater
  handle('installer:update-check', async (_args, { log }) => {
    if (!updates) return null;
    const replaced = await updates.finish();
    const offer = await updates.check().catch(error => {
      log('No check for a new Apps Manager: ' + error.message + '.');
      return null;
    });
    return { replaced, offer };
  });

  handle('installer:update-download', async (_args, { send }) => {
    await updates.download(part => send('installer:update-progress', part));
  });

  // exclusive: it is refused while the head unit is being changed, and nothing starts on the head unit meanwhile
  handle('installer:update-restart', async (_args, { log }) => {
    handingOver = true;
    try {
      log('Starting the new version ...');
      await updates.restart();
    } finally {
      handingOver = false;
    }
    quit();
  }, true);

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

  function released(id) {
    const app = apps.get(id);
    if (!app?.releases) throw new InstallError('Unknown installer operation.');
    return app;
  }

  handle('installer:releases', async ({ id, refresh }, { log }) => {
    const app = released(id);
    if (refresh !== true) return downloads.list(app);
    log(`Checking github.com/${app.releases.repository} for new versions ...`);
    const found = await downloads.list(app, true);
    log(found.problem ? 'The check failed: ' + found.problem + '.' :
      `${found.releases.length} versions found, the newest is ${found.releases[0].version}.`);
    return found;
  });

  handle('installer:download', async ({ id, version }, { log, send }) => {
    const app = released(id);
    await downloads.load(app, version, log, part => send('installer:progress', { step: 'download', part }));
    return downloads.list(app);
  }, true);

  // the files of the look that the window shows, and of no other one
  async function stylePayload(app, style) {
    const pack = await app.loadPayload(styleFolder(app, join(payload, app.payloadFolder ?? app.id), style), true);
    if (app.styles && pack.style !== chosenStyle(app, style)) throw new InstallError('The files are of another style.');
    return pack;
  }

  // a page comes with this build; a phone package comes from its project's releases
  async function bundle(app, { version, style }, log, send) {
    if (!app.releases) return stylePayload(app, style);
    send('installer:progress', { step: 'download', part: 0 });
    return downloads.load(app, version, log, part => send('installer:progress', { step: 'download', part }));
  }

  // a package with two slots also shows what each holds; the state itself stays valid when that cannot be read
  async function withSlots(app, nbt, state, log) {
    if (!app.readSlots || !state || state.restartRequired) return state;
    try {
      return { ...state, slots: await app.readSlots(nbt, state.running) };
    } catch (error) {
      log('The slots could not be read: ' + error.message);
      return state;
    }
  }

  handle('installer:disconnect', async (_args, { log }) => {
    const session = transport;
    transport = null;
    session?.close();
    if (session) log('Disconnected from the head unit.');
  }, true);

  handle('installer:restart', async (_args, { log }) => {
    const session = transport;
    if (!session) throw new InstallError('Connect to the head unit first.');
    await lock(session, async () => {
      const forgiven = [];
      const attempt = async (app, run) => {
        try {
          return await run();
        } catch (error) {
          log(app.name + ': ' + error.message);
        }
      };
      for (const app of apps.values()) {
        const undo = await attempt(app, () => app.remote(session).forgiveStart?.());
        if (undo) forgiven.push([app, undo]);
      }
      try {
        if (transport !== session) throw new InstallError('Restart not confirmed. Connection lost.');
        await restart(session, transportFrom, log);
      } catch (error) {
        for (const [app, undo] of forgiven) await attempt(app, undo);
        throw error;
      }
    }, log);
    // the head unit goes down now; close the session so its loss is not reported as an error
    if (transport === session) transport = null;
    session.close();
  }, true);

  handle('installer:identify', async (_args, { log }) => {
    const session = transport;
    if (!session) throw new InstallError('Connect to the head unit first.');
    const { units, stopped } = await lock(session,
      () => identifyUnits(session, join(payload, 'identify', 'nbt_identify'), log), log);
    return { units, stopped, suggestions: suggestions(apps, profilesFor(units)) };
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
    const session = journal.watch(await connectHeadUnit({ host: host.trim(), port, user: user.trim(), password, localAddress: from }, log, () => {
      journal.write('The SSH connection is closed.');
      if (session !== transport) return;
      transport = null;
      send('installer:disconnected');
    }));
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
        state = await withSlots(app, remote, await manage(app, remote, log).status(), log);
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

  // the folder opens in Explorer; when that fails its path is still in the window's log
  async function openFolder(folder) {
    await shell.openPath(folder);
    return { folder };
  }

  handle('installer:download-logs', async (_args, { log }) => {
    if (!transport) throw new InstallError('Connect to the head unit first.');
    return openFolder(await downloadLogs([...apps.values()], transport, logs, log));
  }, true);

  handle('installer:open-logs', async () => {
    await mkdir(logs, { recursive: true });
    return openFolder(logs);
  });

  handle('installer:operate', async ({ id, operation, settings, version, slot, style }, { log, send }) => {
    const app = apps.get(id);
    if (!app || !transport) throw new InstallError('Connect to the head unit first.');
    const nbt = app.remote(transport);
    const manager = manage(app, nbt, log);
    if (['install', 'uninstall', 'select-slot', 'remove-slot'].includes(operation)) {
      if (!await consent.read()) throw new InstallError('Accept the disclaimer first.');
    }
    switch (operation) {
      case 'install': {
        const { providers, files } = await bundle(app, { version, style }, log, send);
        send('installer:progress', { step: 'connect' });
        const state = await manager.write(operation, () => app.install(nbt, providers, files, log, (step, copied) =>
          send('installer:progress', { step, copied, total: files.length }),
        app.payloadFolder === 'phone' ? { slot } :
          app.styles ? { ...settings, style: chosenStyle(app, style) } : settings));
        return withSlots(app, nbt, state, log);
      }
      case 'uninstall': {
        send('installer:progress', { step: 'connect' });
        send('installer:progress', { step: 'remove' });
        return manager.write(operation);
      }
      case 'select-slot':
      case 'remove-slot': {
        const change = operation === 'select-slot' ? app.selectSlot : app.removeSlot;
        if (!change) throw new InstallError('Unknown installer operation.');
        return withSlots(app, nbt, await manager.write(operation, () => change(nbt, slot, log)), log);
      }
      case 'status':
        return withSlots(app, nbt, await manager.status(), log);
      case 'check-update': {
        const pack = await bundle(app, { version, style }, log, send);
        const result = app.checkUpdate ? await app.checkUpdate(nbt, pack, log) : await checkPageUpdate(nbt, pack.files);
        log(app.name + (result.current ? ' is up to date.' : ': a different version is available.'));
        return result;
      }
      case 'logs': {
        return openFolder(await downloadLogs([app], transport, logs, log));
      }
      default:
        throw new InstallError('Unknown installer operation.');
    }
  }, true);

  // closing during the hand-over is harmless: the old file stays until the new version takes its place
  return { isBusy: () => busy && !handingOver };
}

module.exports = { registerHandlers };
