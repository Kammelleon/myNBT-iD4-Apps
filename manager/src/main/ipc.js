// SPDX-License-Identifier: GPL-3.0-only
const { mkdir, readdir, readFile } = require('node:fs/promises');
const { randomUUID } = require('node:crypto');
const { ipcMain, net, shell } = require('electron');
const { isIPv4 } = require('node:net');
const { join } = require('node:path');
const { DEFAULT_HOST, connect } = require('#nbt/ssh');
const { BUILT_IN_PASSWORD } = require('#nbt/built-in-password');
const { discover, isLinkLocal, listAdapters } = require('#nbt/discover');
const { findOverWifi } = require('#nbt/wifi-search');
const { InstallError } = require('#nbt/errors');
const { DISCLAIMER_CHECKS, consentStore } = require('./consent');
const { discoverApps } = require('./apps');
const { checkPageUpdate } = require('#nbt/page-update');
const { languageList, localize } = require('#nbt/language-pack');
const { chosenPayload, chosenStyle, enginePayload, styleFolder } = require('#nbt/style-choice');
const { exclusive, removal } = require('#nbt/operations');
const { checkEngineTable } = require('#nbt/table-check');
const { restartHeadUnit } = require('#nbt/restart');
const { readWifi } = require('#nbt/phone/wifi');
const { identify } = require('#nbt/identify');
const { profilesFor, suggestions } = require('#nbt/profiles');
const { releaseStore } = require('./releases');
const { silent } = require('./session-log');
const { downloadLogs } = require('./download-logs');
const { wifiCode } = require('./wifi-code');
const { RELEASES_PAGE } = require('./updater');
const { askForceClose } = require('./force-close-dialog');
const { checkAccess } = require('#nbt/access');
const { sshState, unlockSsh, restoreSsh, forceCloseSsh } = require('#nbt/enet/index');
const { validRecord } = require('#nbt/enet/state');
const { scrub } = require('#nbt/phone/privacy');
const { OPTIONS, readOption, setOption } = require('#nbt/head-unit-options');

// the same redaction the saved log uses, so an SSH error shown in the window never exposes a VIN the on-disk
// log would strip
const clean = text => scrub(Buffer.from(String(text), 'utf8')).data.toString('utf8');

// a result with its VIN shortened to the last seven characters for the window; the full value stays in the
// main process, where record matching needs it
const maskVin = result => (result && typeof result.vin === 'string'
  ? { ...result, vin: '…' + result.vin.slice(-7) } : result);

const RECORD_NAME = /^\d{8}T\d{6}Z_[0-9a-f]{32}\.json$/;   // a state record file: 20261221T230818Z_<32 hex>.json
const sameIdentity = (a, b) => Array.isArray(a) && Array.isArray(b) && a.length === b.length &&
  a.every((item, index) => item === b[index]);

// the engine writes created_utc as new Date(...).toISOString() (YYYY-MM-DDTHH:MM:SS.sssZ). A value counts only
// if it round-trips to that exact string, or to its whole-second form; this rejects a local (Z-less) time, an
// explicit offset, a date only, a rolled-over impossible date (Feb 29 of a common year) and a truncated fraction
const createdTime = value => {
  if (typeof value !== 'string') return null;
  const time = Date.parse(value);
  if (Number.isNaN(time)) return null;
  const canonical = new Date(time).toISOString();
  const wholeSecond = canonical.endsWith('.000Z') ? canonical.slice(0, -5) + 'Z' : null;
  return value === canonical || value === wholeSecond ? time : null;
};

// a saved record read for selection: null if it is absent, not valid json, or ineligible; a real I/O error
// (a locked or unreadable file) is surfaced so it is never mistaken for "no record"
async function readRecord(path) {
  let text;
  try {
    text = await readFile(path, 'utf8');
  } catch (error) {
    if (error.code === 'ENOENT') return null;   // vanished during the scan; the other records still stand
    throw new InstallError('Could not read a saved SSH state record; run Check SSH again in a moment.');
  }
  try {
    const record = JSON.parse(text);
    return validRecord(record) ? record : null;
  } catch {
    return null;   // junk or an ineligible record is not a candidate
  }
}

const isEndpoint = last => isIPv4(last?.host ?? '') && Number.isInteger(last.port) && last.port >= 1 && last.port <= 65535;
const pick = (object, keys) => Object.fromEntries(keys.map(key => [key, object[key]]));

function registerHandlers({ root, payload, userData, apps = discoverApps(root), connectHeadUnit = connect,
  findHeadUnit = discover, searchWifi = findOverWifi, adapters = listAdapters, restart = restartHeadUnit, lock = exclusive, manage = removal,
  identifyUnits = identify, probeSshState = sshState, openSsh = unlockSsh, closeSsh = restoreSsh,
  forceClose = forceCloseSsh, confirmForceClose = askForceClose, builtInPassword = BUILT_IN_PASSWORD,
  downloads = releaseStore({ folder: join(userData, 'packages'), fetch: (url, options) => net.fetch(url, options) }),
  updates = null, quit = () => {}, journal = silent,
  options = { read: readOption, set: setOption }, carWifi = readWifi }) {
  const consent = consentStore(userData);
  const logs = journal.folder ?? join(userData, 'logs');
  const sshStateDir = join(userData, 'ssh-state');
  let transport;
  let transportFrom;
  let busy = false;
  let handingOver = false;
  let search;
  // a single-use token bound to the exact unit the last Check found open with no saved record, so consent to a
  // force-close is tied to that one check; any later Check, open, restore or connect clears it
  let pendingForceClose = null;

  // scrubError redacts a VIN from this channel's error before it reaches the window; only the SSH channels
  // carry one, and scrubbing every channel would also strip the host:port a connection error needs
  function handle(channel, action, exclusive = false, scrubError = false) {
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
      try {
        const { password, ...rest } = args !== null && typeof args === 'object' ? args : { value: args };
        const shown = ['installer:connect', 'installer:check-access'].includes(channel)
          ? connectionLog(rest) : rest;
        journal.write(`> ${channel.replace('installer:', '')} ${JSON.stringify(shown)}`);
        const value = await action(args, { log, send, event });
        journal.write(`< ${channel.replace('installer:', '')} done in ${Date.now() - started} ms`);
        return { value };
      } catch (error) {
        journal.failure(`< ${channel.replace('installer:', '')} failed after ${Date.now() - started} ms`, error);
        const message = scrubError ? clean(error.message) : error.message;
        send('installer:log', 'Error: ' + message);
        return { error: message };
      } finally {
        if (exclusive) busy = false;
      }
    });
  }

  handle('installer:initialize', async () => ({
    consent: await consent.read(),
    version: require(join(root, 'package.json')).version,
    host: DEFAULT_HOST,
    languages: await languageList(payload),
    apps: [...apps.values()].map(app => ({
      ...pick(app, ['id', 'name', 'description', 'image', 'engine', 'controlUnit', 'settingsFields', 'payloadFolder',
        'authors', 'project', 'updated', 'changed', 'order', 'isNew', 'releases', 'styles',
        'previews']),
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

  handle('installer:search-wifi', async ({ localAddress, last } = {}, { log }) => {
    const from = adapterAddress(localAddress);
    search = new AbortController();
    try {
      return await searchWifi({ signal: search.signal, log, localAddress: from, adapters: adapters(),
        last: isEndpoint(last) ? last : undefined });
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

  // the files of the look and the language that the window shows and for the chosen kind of gearbox, and of no other ones
  async function stylePayload(app, { style, language, dids }) {
    const folder = styleFolder(app, join(payload, app.payloadFolder ?? app.id), style, dids);
    const pack = await app.loadPayload(folder, true);
    if (app.styles && pack.style !== chosenPayload(app, style, dids)) {
      throw new InstallError('The files are of another style or for another gearbox.');
    }
    const said = await (app.localize ?? localize)(enginePayload(app, pack, dids), folder, language);
    return app.dress ? app.dress(said, dids) : said;
  }

  // a page comes with this build; a phone package comes from its project's releases
  async function bundle(app, { version, ...look }, log, send) {
    if (!app.releases) return stylePayload(app, look);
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

  const detectUnits = (session, log) => lock(session,
    () => identifyUnits(session, join(payload, 'identify', 'nbt_identify'), log), log);

  handle('installer:identify', async (_args, { log }) => {
    const session = transport;
    if (!session) throw new InstallError('Connect to the head unit first.');
    const { units, stopped } = await detectUnits(session, log);
    return { units, stopped, suggestions: suggestions(apps, profilesFor(units)) };
  }, true);

  // without a choice it only reads
  handle('installer:option', async ({ id, on: choice }, { log }) => {
    const session = transport;
    if (!session) throw new InstallError('Connect to the head unit first.');
    if (choice === undefined) return options.read(session, id);
    if (!await consent.read()) throw new InstallError('Accept the disclaimer first.');
    const on = await lock(session, () => options.set(session, id, choice), log);
    log(`${OPTIONS[id].name}: ${on ? 'on' : 'off'}. Restart the NBT to apply it.`);
    return on;
  }, true);

  handle('installer:consent', async ({ checks }) => {
    if (checks !== DISCLAIMER_CHECKS) throw new InstallError('Tick all the boxes first.');
    await consent.accept();
  });

  function connectionLog(options) {
    const shown = {};
    for (const name of ['host', 'port', 'user', 'localAddress']) {
      const value = options[name];
      if (typeof value === 'string' || typeof value === 'number') shown[name] = value;
    }
    return shown;
  }

  function connectionOptions({ host, port, user, password, localAddress }) {
    if (typeof host !== 'string' || !host.trim() || !Number.isInteger(port) || port < 1 || port > 65535 ||
        typeof user !== 'string' || !user.trim() || typeof password !== 'string') {
      throw new InstallError('Fill in the address, the port (1 to 65535) and the user.');
    }
    // automatic: a head unit on the ENET link is reached from the PC's only 169.254 adapter, if there is just one
    let from = adapterAddress(localAddress);
    const linked = adapters().filter(adapter => adapter.linkLocal);
    if (from === undefined && isLinkLocal(host.trim())) {
      if (linked.length > 1) throw new InstallError('Choose the network adapter connected to the head unit.');
      if (linked.length === 1) from = linked[0].address;
    }
    return { host: host.trim(), port, user: user.trim(), password, localAddress: from };
  }

  async function login(options, { log, event, send }, checking) {
    let session;
    let lost = false;
    const close = () => {
      lost = true;
      journal.write('The SSH connection is closed.');
      if (checking || !session || session !== transport) return;
      transport = null;
      send('installer:disconnected');
    };
    const remote = await connectHeadUnit(options, log, close);
    try {
      if (lost || event.sender.isDestroyed()) throw new InstallError('SSH error: Connection lost.');
      const result = await checkAccess(remote);
      if (lost || event.sender.isDestroyed()) throw new InstallError('SSH error: Connection lost.');
      if (checking) return result;
      session = journal.watch(remote);
      transport = session;
      return session;
    } finally {
      if (!session) remote.close();
    }
  }

  function requireOffline() {
    if (transport) throw new InstallError('Disconnect from the head unit first.');
  }

  handle('installer:check-access', async (args, context) => {
    requireOffline();
    return login(connectionOptions(args), context, true);
  }, true);

  // SSH over ENET: opening SSH is a step before an SSH login, so these run only while disconnected. State
  // records are kept per unit under the user data folder; a close restores the record for the connected unit.
  async function savedRecords() {
    let entries;
    try {
      entries = await readdir(sshStateDir, { withFileTypes: true });
    } catch (error) {
      if (error.code === 'ENOENT') return [];   // nothing has been opened yet
      throw error;
    }
    // only regular files the engine itself named, newest last; a stray folder or other .json is ignored
    return entries.filter(entry => entry.isFile() && RECORD_NAME.test(entry.name)).map(entry => entry.name).sort();
  }

  // the newest saved record that matches the unit on all three bindings the engine checks (VIN, hardware
  // identity, head-unit address), with its parsed record; shared by Check and Close so both resolve the same
  // record. Returns { ambiguous } when matches exist but cannot be ordered (an unreadable or tied creation
  // time), or null when none match. Order is by the record's own millisecond created_utc, not the file name.
  async function newestMatch(names, { vin, huIp, identity }) {
    const mine = [];
    for (const name of names) {
      const record = await readRecord(join(sshStateDir, name));   // a real read error stops here, not a false "none"
      if (record && record.vin === vin && record.hu_ip === huIp && sameIdentity(record.identity, identity)) {
        mine.push({ path: join(sshStateDir, name), record, created: createdTime(record.created_utc) });
      }
    }
    if (!mine.length) return null;
    // whether any matching record still needs closing; an ambiguous order never offers Close for an all-closed set
    const anyOpen = mine.some(entry => entry.record.phase !== 'closed');
    if (mine.some(entry => entry.created === null)) {
      return { ambiguous: 'A saved SSH state record for this head unit has an unreadable creation time; ' +
        'cannot tell which is newest. Resolve the records in the state folder before closing.', anyOpen };
    }
    mine.sort((a, b) => a.created - b.created);
    if (mine.length > 1 && mine.at(-1).created === mine.at(-2).created) {
      return { ambiguous: 'Two saved SSH state records for this head unit share a creation time; ' +
        'cannot tell which is newest. Resolve the records in the state folder before closing.', anyOpen };
    }
    return mine.at(-1);
  }

  // the record to close for the unit on the cable: the only one saved, or the newest that matches it, so the
  // engine will accept it. The engine still verifies independently on close.
  async function recordToClose(localAddress, log) {
    const names = await savedRecords();
    if (!names.length) throw new InstallError('No saved SSH state to restore; open SSH first.');
    if (names.length === 1) return join(sshStateDir, names[0]);
    const chosen = await newestMatch(names, await probeSshState({ localAddress, log }));
    if (!chosen) throw new InstallError('No saved SSH state for the connected head unit; open SSH on it first.');
    if (chosen.ambiguous) throw new InstallError(chosen.ambiguous);
    return chosen.path;
  }

  // whether a saved original state still waits to be restored for the unit on the cable; drives the Close button.
  // It requires a valid record that matches this unit (VIN, identity and address) whatever the file count, so an
  // unrelated or malformed record never enables Close. A record-read failure counts as no record, so a transient
  // read error does not fail the read-only probe. An ambiguous match is offered so its diagnostic surfaces on the
  // attempt.
  async function unclosedRecordExists(state) {
    try {
      const names = await savedRecords();
      if (!names.length) return false;
      const chosen = await newestMatch(names, state);
      if (!chosen) return false;
      // a closed record never offers Close, whatever its timestamp; an ambiguous order offers it only while a
      // matching record is still unclosed, so its diagnostic can surface on the attempt
      if (chosen.ambiguous) return chosen.anyOpen;
      return chosen.record.phase !== 'closed';
    } catch {
      return false;
    }
  }

  // force-close is offered only when there is certainly no saved record for this VIN and the record store read
  // cleanly: any record for this VIN (a restore case, a closed record, or a changed identity or address) or any
  // unreadable or unclassifiable record blocks it, so a disk error or an in-progress open can never enable it
  async function forceCloseEligible({ vin }) {
    try {
      for (const name of await savedRecords()) {
        const record = await readRecord(join(sshStateDir, name));
        if (record === null) return false;      // a record file we cannot classify: do not offer
        if (record.vin === vin) return false;   // any saved state for this unit: not a blind-close case
      }
      return true;
    } catch {
      return false;                             // a real read error: do not offer (Check SSH still works)
    }
  }

  handle('installer:ssh-state', async ({ localAddress } = {}, { log }) => {
    requireOffline();
    pendingForceClose = null;                    // a fresh Check invalidates any earlier force-close consent
    const adapter = adapterAddress(localAddress);
    const state = await probeSshState({ localAddress: adapter, log });
    // hasSavedRecord lets the window offer Close only when there is an original state to restore; the full
    // VIN is used for matching before maskVin shortens it for the window
    const hasSavedRecord = await unclosedRecordExists(state);
    // a unit found open with no saved record can be force-closed instead: bind consent to this exact check with
    // a single-use token; the gateway and link stay in the main process and never reach the window
    let forceClose = null;
    if (!hasSavedRecord && state.port === 'open' && state.debug === 1 && await forceCloseEligible(state)) {
      forceClose = randomUUID();
      pendingForceClose = { id: forceClose, adapter,
        target: { vin: state.vin, identity: state.identity, huIp: state.huIp, gateway: state.gateway, link: state.link } };
    }
    return { ...maskVin(pick(state, ['huIp', 'vin', 'debug', 'port', 'identity'])), hasSavedRecord, forceClose };
  }, true, true);

  handle('installer:ssh-unlock', async ({ localAddress } = {}, { log }) => {
    requireOffline();
    pendingForceClose = null;
    const address = adapterAddress(localAddress);   // reject a gone adapter before creating the folder
    await mkdir(sshStateDir, { recursive: true });
    return maskVin(await openSsh({ localAddress: address, log, stateDir: sshStateDir }));
  }, true, true);

  handle('installer:ssh-restore', async ({ localAddress } = {}, { log }) => {
    requireOffline();
    pendingForceClose = null;
    const address = adapterAddress(localAddress);
    const statePath = await recordToClose(address, log);
    return maskVin(await closeSsh({ localAddress: address, log, statePath }));
  }, true, true);

  // close SSH on a unit opened by another tool, with no saved record. Consent is a native prompt that shows the
  // full VIN; the single-use token binds it to the exact Check that offered it, and eligibility is re-checked
  // after consent, so a record that appears in the meantime sends the owner to the record-bound restore instead.
  handle('installer:ssh-force-close', async ({ id } = {}, { log, event }) => {
    requireOffline();
    const pending = pendingForceClose;               // the handler is exclusive, so the token cannot change here
    if (!pending || pending.id !== id) throw new InstallError('This SSH check has expired. Run Check SSH again.');
    const address = adapterAddress(pending.adapter); // the adapter the check used must still be present
    const uncertain = 'Could not confirm this unit has no saved state. Run Check SSH again; ' +
      'if one exists, use Close SSH to restore it instead.';
    if (!await forceCloseEligible(pending.target)) { pendingForceClose = null; throw new InstallError(uncertain); }
    // the token survives a cancelled prompt, so the owner can press Close SSH again without re-running Check
    if (!await confirmForceClose(event.sender, { vin: pending.target.vin, address: pending.target.huIp })) {
      return { cancelled: true };
    }
    pendingForceClose = null;                         // consent given: spend the token now, before acting
    if (!await forceCloseEligible(pending.target)) throw new InstallError(uncertain);   // re-checked after consent
    return maskVin(await forceClose({ localAddress: address, log, expected: pending.target }));
  }, true, true);

  handle('installer:connect', async (args, context) => {
    const { log } = context;
    pendingForceClose = null;
    const options = connectionOptions(args.builtInPassword === true ? { ...args, password: builtInPassword } : args);
    transport?.close();
    transport = null;
    const session = await login(options, context, false);
    if (session !== transport) throw new InstallError('SSH error: Connection lost.');
    transportFrom = options.localAddress;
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

  // the answer goes to the window only, never to the log
  handle('installer:wifi', async () => {
    if (!transport) throw new InstallError('Connect to the head unit first.');
    const wifi = await carWifi(transport);
    return wifi && { ...wifi, code: wifiCode(wifi) };
  }, true);

  handle('installer:download-logs', async (_args, { log }) => {
    if (!transport) throw new InstallError('Connect to the head unit first.');
    return openFolder(await downloadLogs([...apps.values()], transport, logs, log));
  }, true);

  handle('installer:open-logs', async () => {
    await mkdir(logs, { recursive: true });
    return openFolder(logs);
  });

  handle('installer:operate', async ({ id, operation, settings, version, slot, style, language }, { log, send }) => {
    const app = apps.get(id);
    if (!app || !transport) throw new InstallError('Connect to the head unit first.');
    const nbt = app.remote(transport);
    const manager = manage(app, nbt, log);
    if (['install', 'uninstall', 'select-slot', 'remove-slot'].includes(operation)) {
      if (!await consent.read()) throw new InstallError('Accept the disclaimer first.');
    }
    switch (operation) {
      case 'install': {
        await checkEngineTable(transport, settings, () => detectUnits(transport, log), log);
        const dids = settings?.dids;
        if (app.styles) log('Style: ' + chosenPayload(app, style, dids));
        const { providers, files, words } = await bundle(app, { version, style, language, dids }, log, send);
        send('installer:progress', { step: 'connect' });
        const state = await manager.write(operation, () => app.install(nbt, providers, files, log, (step, copied) =>
          send('installer:progress', { step, copied, total: files.length }),
        app.payloadFolder === 'phone' ? { slot } :
          { ...settings, ...(app.styles && { style: chosenStyle(app, style) }), words }));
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
        // an update is for the gearbox and the engine the app was installed for, whatever the window shows by now
        const dids = app.dress ? await nbt.readChoices() :
          app.manualGearbox || app.diesel ? await nbt.readChannels() : undefined;
        const pack = await bundle(app, { version, style, language, dids }, log, send);
        const result = app.checkUpdate ? await app.checkUpdate(nbt, pack, log) : await checkPageUpdate(nbt, pack);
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
