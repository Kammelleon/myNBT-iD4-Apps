// SPDX-License-Identifier: GPL-3.0-only
// the connection screen without its elements: which screen shows, the unit the ENET check found and the login target
(function (root) {
  const SSH_PORT = 22;
  const WIFI_PORT = 8000;
  const SSH_USER = 'root';
  const NO_LIST = 'Could not read the network adapters.';
  const NO_WIFI = 'No head unit over Wi-Fi or ENET.';
  const ADAPTERS_CHANGED = 'The network adapters changed';
  const LABELS = {
    unlocked: ['connected', 'Unit unlocked'],
    locked: ['offline', 'Unit locked'],
    unclear: ['offline', 'SSH state unclear'],
  };

  // locked is only the exact state the engine opens from; a timed-out probe or another debug state is neither
  function lockState({ port, debug }) {
    if (port === 'open') return 'unlocked';
    return port === 'refused' && debug === 0 ? 'locked' : 'unclear';
  }

  // no answer at all lets the search go on with the TCP scan; two gateways or a failed read must be shown instead
  const isNoUnitError = message => /^No ENET gateway/i.test(String(message));

  // ui: isBusy, isConnected, begin(label), end, progress(label), notice(text, tone, detail, changedKey), clearNotices,
  // clearPassword, endSession, changed. confirm(name) asks the user and resolves to true or false.
  function createConnection({ api, confirm, ui }) {
    let screen = 'start';   // start, auto-locked, auto-unlocked or manual
    let unit = null;        // the last ENET answer, with the adapters it was read through
    let fallback = '';
    let last = null;        // the address and port of the last login made by hand
    // where each part came from: default, unit (ENET check), scan (TCP search) or typed
    let target = { host: '', port: String(SSH_PORT), hostFrom: 'default', portFrom: 'default' };
    let adapters = [];
    let adapter = '';       // the chosen adapter's address, empty for automatic
    let sessionHost = null;
    let searching = false;
    let stopped = false;
    let refused = false;    // the unit did not take the built-in password, so Auto-connect asks for one

    const idle = () => !ui.isBusy() && !ui.isConnected();
    // the whole set counts, since Automatic can point at another adapter without the choice changing
    const keyOf = list => JSON.stringify([adapter,
      list.map(entry => [entry.name, entry.address, entry.linkLocal].join('|')).sort()]);
    const adapterKey = () => keyOf(adapters);
    const current = () => unit !== null && unit.adapterKey === adapterKey();
    const onTarget = () => unit !== null && target.host.trim() === unit.huIp && Number(target.port) === SSH_PORT;
    const askToOpen = () => current() && lockState(unit) === 'locked' &&
      (screen === 'auto-locked' || screen === 'manual' && onTarget());
    const showLogin = () => screen === 'auto-unlocked' ? current() : screen === 'manual' && !askToOpen();
    const askPassword = () => showLogin() && (screen === 'manual' || refused);
    const offerClose = () => ui.isConnected() && current() && Boolean(unit.hasSavedRecord) && unit.huIp === sessionHost;
    // a unit found open with no saved record can be force-closed while disconnected, right after a Check; in
    // manual mode the typed address must match the checked unit, as Open SSH requires, so the form and the
    // offered action never point at different endpoints
    const offerForceClose = () => !ui.isConnected() && current() && Boolean(unit && unit.forceClose) &&
      lockState(unit) === 'unlocked' && (screen === 'auto-unlocked' || screen === 'manual' && onTarget());
    const canOpen = () => idle() && askToOpen();
    const canClose = () => !ui.isBusy() && offerClose();
    const canForceClose = () => !ui.isBusy() && offerForceClose();

    function setTarget(next) {
      const before = target;
      target = { ...target, ...next };
      if (target.host !== before.host || target.port !== before.port) ui.clearPassword();
    }

    const found = (host, port, from) => setTarget({ host, port: String(port), hostFrom: from, portFrom: from });

    function retire(...sources) {
      const from = last ? 'typed' : 'default';
      if (sources.includes(target.hostFrom)) setTarget({ host: last?.host ?? fallback, hostFrom: from });
      if (sources.includes(target.portFrom)) setTarget({ port: String(last?.port ?? SSH_PORT), portFrom: from });
    }

    // whatever was found belongs to the old context; what the user typed stays
    function forget() {
      unit = null;
      refused = false;
      retire('unit', 'scan');
      ui.clearPassword();
      if (screen !== 'manual') screen = 'start';
    }

    async function readAdapters() {
      try {
        return await api.adapters();
      } catch {
        throw new Error(NO_LIST);
      }
    }

    function applyAdapters(list) {
      const before = adapterKey();
      adapters = list;
      if (!list.some(({ address }) => address === adapter)) adapter = '';
      const changed = adapterKey() !== before;
      if (changed) forget();
      return changed;
    }

    // for the drop-down only; an unreadable list keeps the old one, since every use of a found unit reads it again
    async function refreshAdapters() {
      const list = await readAdapters().catch(() => null);
      if (!list || !idle()) return;
      const known = unit;
      if (applyAdapters(list)) {
        ui.clearNotices();
        if (known) ui.notice(ADAPTERS_CHANGED, 'info', 'Check the head unit again.');
      }
      ui.changed();
    }

    // read right before a found unit is used: neither an old list nor an unreadable one may stand for the network now
    async function sameNetwork(eligible) {
      const list = await readAdapters().catch(() => null);
      if (!eligible()) return false;
      if (!list) {
        ui.notice(NO_LIST);
        return false;
      }
      if (keyOf(list) === adapterKey()) return true;
      if (ui.isConnected()) {
        ui.notice(ADAPTERS_CHANGED, 'info', 'SSH was not closed and you are still connected. To close it, disconnect ' +
          'and check the unit again.');
      } else {
        applyAdapters(list);
        ui.notice(ADAPTERS_CHANGED, 'info', 'Nothing was sent. Check the head unit again.');
      }
      return false;
    }

    async function run(label, action, failed = () => {}) {
      ui.begin(label);
      try {
        await action();
      } catch (error) {
        // the real state is uncertain now, so nothing found earlier stays usable
        if (!ui.isConnected()) {
          unit = null;
          if (screen !== 'manual') screen = 'start';
          failed();
        }
        ui.notice(error.message);
      } finally {
        ui.end();
      }
    }

    // read-only
    async function probe() {
      applyAdapters(await readAdapters());
      const state = await api.sshState({ localAddress: adapter || undefined });
      return { ...state, adapterKey: adapterKey() };
    }

    function explainUnclear({ vin, debug, port }) {
      const word = debug === 1 ? 'on' : debug === 0 ? 'off' : 'unknown';
      ui.notice('SSH state unclear', 'info', `${vin} · debug ${word} · port 22 ${port}. Try again in a moment.`);
    }

    async function autoConnect() {
      if (!idle() || screen !== 'start') return;
      unit = null;
      refused = false;
      await run('Checking the head unit…', async () => {
        const answer = await probe().catch(overWifi);
        if (!answer) return;
        const state = lockState(answer);
        if (state === 'unclear') return explainUnclear(answer);
        unit = answer;
        screen = 'auto-' + state;
      });
    }

    // the server on port 8000 has a login of its own, so the form opens with its address and waits for the password
    async function overWifi(error) {
      if (!isNoUnitError(error.message)) throw error;
      const server = await searchWifi();
      if (server === undefined) throw error;
      if (!server) throw new Error(NO_WIFI);
      if (!await adopt(server)) return;
      screen = 'manual';
    }

    function searchWifi() {
      ui.progress('Searching over Wi-Fi…');
      return api.searchWifi({ localAddress: adapter, last });
    }

    function manual() {
      if (!idle() || screen !== 'start') return;
      ui.clearNotices();
      screen = 'manual';
      ui.changed();
    }

    function back() {
      if (!idle()) return;
      ui.clearNotices();
      screen = 'start';
      forget();
      ui.changed();
    }

    async function check() {
      if (!idle() || screen !== 'manual') return;
      await run('Checking the head unit…', async () => {
        unit = await probe();
        // what the user typed or searched for is never replaced by a check
        if (['default', 'unit'].includes(target.hostFrom)) setTarget({ host: unit.huIp, hostFrom: 'unit' });
        if (['default', 'unit'].includes(target.portFrom)) setTarget({ port: String(SSH_PORT), portFrom: 'unit' });
        if (!onTarget()) {
          ui.notice('The head unit answered at ' + unit.huIp, 'info',
            'Your address and port were kept. The check covers port 22 of that unit; Search fills its address in.');
        } else if (lockState(unit) === 'unclear') explainUnclear(unit);
      }, () => retire('unit'));
    }

    async function search() {
      if (searching) {
        stopped = true;
        api.cancelSearch();
        return;
      }
      if (!idle() || screen !== 'manual') return;
      forget();
      searching = true;
      stopped = false;
      await run('Checking the head unit…', async () => {
        try {
          await find();
        } finally {
          searching = false;
        }
      });
    }

    async function find() {
      let answer = null;
      try {
        answer = await probe();
      } catch (error) {
        if (!isNoUnitError(error.message)) throw error;
      }
      if (stopped) return;
      if (answer) {
        unit = answer;
        found(unit.huIp, SSH_PORT, 'unit');
        if (lockState(unit) === 'unclear') explainUnclear(unit);
        return;
      }
      const near = await searchWifi();
      if (stopped) return;
      if (near) return adopt(near);
      ui.progress('Searching for SSH…');
      const server = await api.search({ localAddress: adapter }).catch(error => {
        throw near === null && /^No ENET link/.test(error.message) ? new Error(NO_WIFI) : error;
      });
      // a stopped search may still return a server that answered before Stop
      if (stopped) return;
      if (!server) throw new Error('No SSH server found');
      await adopt(server);
    }

    // fills in a server that a search found; true when it can be used
    async function adopt(server) {
      const list = await readAdapters().catch(() => null);
      if (searching && stopped) return false;
      if (!list) throw new Error(NO_LIST);
      const from = list.find(({ address }) => address === server.localAddress);
      const changed = applyAdapters(list);
      // a server is reachable only through the adapter that found it
      if (!from && (changed || server.localAddress)) {
        ui.notice(ADAPTERS_CHANGED, 'info', 'The server found was reached another way. Search again.');
        return false;
      }
      if (from) adapter = from.address;
      found(server.host, server.port, 'scan');
      if (server.port === WIFI_PORT) {
        ui.foundOverWifi();
        ui.notice('Head unit found', 'info', 'Enter the user and password of its web interface on port 8000.');
      }
      return true;
    }

    async function open() {
      if (!canOpen()) return;
      if (!await confirm('ssh-unlock')) return;
      if (!canOpen()) return;
      await run('Opening SSH…', async () => {
        if (!await sameNetwork(askToOpen)) return;
        const result = await api.unlockSsh({ localAddress: adapter || undefined });
        // an already open unit has no original state saved by this open, so it offers no Close
        unit = { huIp: result.huIp, vin: result.vin, port: 'open', debug: 1, hasSavedRecord: !result.alreadyOpen,
          adapterKey: adapterKey() };
        if (screen === 'auto-locked') screen = 'auto-unlocked';
        if (result.alreadyOpen) ui.notice('SSH was already open', 'info', 'No change was made.');
      });
    }

    async function close() {
      if (!canClose()) return;
      if (!await confirm('ssh-restore')) return;
      if (!canClose()) return;
      await run('Closing SSH…', async () => {
        // a refusal here keeps the session; past it, the main process closes SSH only without one
        if (!await sameNetwork(offerClose)) return;
        await api.disconnect();
        ui.endSession();
        await api.restoreSsh({ localAddress: adapter || undefined });
        ui.notice('SSH is closed', 'good', 'The head unit is back in its saved original state.');
      });
    }

    // force-close has no saved state to restore; the owner confirms in a native prompt the main process shows
    async function forceClose() {
      if (!canForceClose()) return;
      const token = unit.forceClose;
      await run('Closing SSH…', async () => {
        if (!await sameNetwork(offerForceClose)) return;
        const result = await api.forceCloseSsh({ id: token, localAddress: adapter || undefined });
        if (result.cancelled) return;   // the native prompt was cancelled; nothing was sent
        unit = null;                    // the unit is locked now; drop the stale check so the screen resets
        screen = 'start';
        ui.notice('SSH is closed', 'good', result.alreadyClosed
          ? 'The unit was already locked; nothing was sent.'
          : 'The unit is forced to the standard locked state (debug off, port 22 refused). ' +
            'If it ever shows unlocked again, connect and use Restart NBT in the Manager.');
      });
    }

    function selectAdapter(address) {
      if (!idle() || address === adapter) return;
      adapter = address;
      forget();
      ui.clearNotices();
      ui.changed();
    }

    // part is host or port; the other one keeps where it came from
    function edit(part, value) {
      if (!idle() || screen !== 'manual') return;
      setTarget({ [part]: value, [part + 'From']: 'typed' });
      unit = null;
      ui.clearNotices();
      ui.changed();
    }

    // what Connect sends, or null while there is nothing to sign in to
    function loginOptions({ user, password }) {
      if (!idle() || !showLogin()) return null;
      if (screen === 'manual') {
        return { host: target.host.trim(), port: Number(target.port), user, password, localAddress: adapter };
      }
      const login = { host: unit.huIp, port: SSH_PORT, user: SSH_USER, localAddress: adapter };
      // the main process fills in the built-in password, so the window never holds it
      return refused ? { ...login, password } : { ...login, builtInPassword: true };
    }

    // after Auto-connect or its Open SSH the login follows by itself; Manual always waits for Connect
    const signsIn = () => idle() && screen === 'auto-unlocked' && showLogin() && !refused;

    // called with the screen already busy; a login typed by hand rests on nothing that was found
    async function confirmLogin() {
      if (!unit && !['unit', 'scan'].includes(target.hostFrom)) return true;
      return sameNetwork(showLogin);
    }

    function loginFailed(message) {
      if (screen === 'auto-unlocked' && !refused && /^Login failed/.test(message)) {
        refused = true;
        ui.notice('Enter the SSH password', 'info', 'This head unit did not accept the built-in password.');
        return;
      }
      ui.notice(message, 'error');
    }

    function status() {
      if (ui.isConnected()) return { state: 'connected', text: 'Connected' + (sessionHost ? ' · ' + sessionHost : '') };
      if (unit) {
        const [state, text] = LABELS[lockState(unit)];
        return { state, text: text + ' · ' + unit.huIp };
      }
      if (screen === 'manual' && target.hostFrom === 'scan' && target.portFrom === 'scan') {
        return { state: 'offline', text: 'SSH server found · ' + target.host + ':' + target.port };
      }
      return { state: 'offline', text: 'Not connected' };
    }

    function view() {
      const connected = ui.isConnected();
      return {
        screen: connected ? 'connected' : screen,
        askToOpen: !connected && askToOpen(),
        login: !connected && showLogin(),
        password: !connected && askPassword(),
        close: offerClose(),
        forceClose: offerForceClose(),
        canOpen: canOpen(),
        canClose: canClose(),
        canForceClose: canForceClose(),
        status: status(),
        target, adapters, adapter, searching,
      };
    }

    return {
      view, autoConnect, manual, back, check, search, open, close, forceClose, selectAdapter, edit, refreshAdapters,
      loginOptions, signsIn, confirmLogin, loginFailed,
      setDefault(host) {
        fallback = host;
        retire('default');
      },
      // an earlier login made by hand counts as typed, so a check or a lost unit leaves it alone
      remember({ host, port }) {
        last = { host, port };
        setTarget({ host, port: String(port), hostFrom: 'typed', portFrom: 'typed' });
      },
      sessionStarted(host) {
        sessionHost = host;
      },
      sessionEnded() {
        sessionHost = null;
        screen = 'start';
        forget();
      },
    };
  }

  const exported = { createConnection, lockState, isNoUnitError };
  if (typeof module === 'object' && module.exports) module.exports = exported;
  else root.createConnection = createConnection;
})(this);
