// SPDX-License-Identifier: GPL-3.0-only
const api = window.installer;
const byId = id => document.getElementById(id);
const form = byId('connection');
const picker = byId('apps');
const actions = [...document.querySelectorAll('[data-operation]')];
const STEPS = {
  install: [['connect', 'Connect'], ['framework', 'Check head unit'], ['copy', 'Copy files'],
    ['guard', 'Arm startup guard']],
  uninstall: [['connect', 'Connect'], ['remove', 'Disable loading']],
  download: [['download', 'Download']],
};
const BAR = { install: [8, 20, 35, 90], uninstall: [20, 60] };
let running = 'install';

const states = new Map();
// apps whose package on the head unit differs from the one in this build, found by Check for updates
const updates = new Set();
// values typed for an app stay until it is installed or the head unit changes; until then the fields show the head
// unit's values, then the defaults
const editedSettings = new Map();
// per app, the fields the user set by hand; detection fills only the others
const userKeys = new Map();
let apps = [];
let selected;
let connected = false;
let consent = false;
let busy = false;
let progress;
// a passing status over the one the connection screen derives: work under way, or a lost connection
let passing = null;
// the login refused for a changed key, while its notice is up
let changedKey = null;
let shownScreen;
let shownAdapters;

function appState() {
  return states.get(selected);
}

function updateState(descriptor, state) {
  const key = descriptor.payloadFolder ?? descriptor.id;
  for (const app of apps) {
    if ((app.payloadFolder ?? app.id) === key) states.set(app.id, state);
  }
}

function summary(state, app) {
  if (!connected) return 'Not connected';
  if (!state || state.error) return 'Status unavailable';
  if (state.restartRequired) return 'Restart required';
  if (state.flags?.older) return 'Older package';
  if (state.flags?.rejected) return 'Repair required';
  if (state.flags?.disabled) return 'Turned off';
  if (!state.installed) return 'Not installed';
  if (state.flags?.older) return 'Older package';
  // install writes armed last, so a folder without it is an install or uninstall that did not finish
  if (!state.flags?.armed) return 'Incomplete';
  if (state.flags?.idle) return 'Not started';
  return app && releases.state(app, state.version) === 'older' ? 'Update available' : 'Installed';
}

function render() {
  window.managerUpdate.show(busy);
  const descriptor = apps.find(({ id }) => id === selected);
  const state = appState();
  const installed = connected && state?.installed === true;
  for (const card of document.querySelectorAll('.app-card')) {
    const status = summary(states.get(card.dataset.id), apps.find(({ id }) => id === card.dataset.id));
    const label = card.querySelector('.app-status');
    // every tile would say Not connected, so the status appears only with a head unit
    label.textContent = connected ? status : '';
    label.dataset.tone = ['Installed', 'Update available'].includes(status) ? 'good' :
      ['Restart required', 'Repair required', 'Turned off', 'Incomplete', 'Not started'].includes(status) ? 'bad' : '';
    card.disabled = busy;
  }
  renderConnection();
  byId('restart').hidden = byId('download-logs').hidden = byId('detect').hidden = !connected;
  if (!connected) window.controlUnits.clear();
  for (const input of byId('settings-fields').querySelectorAll('input, select')) input.disabled = busy;
  byId('settings-profile').disabled = busy;
  if (descriptor?.settingsFields && !editedSettings.has(descriptor.id)) fillSettings(descriptor, savedSettings(descriptor));
  byId('settings-reset').disabled = busy;
  byId('restart').disabled = byId('download-logs').disabled = byId('detect').disabled = busy;
  byId('app').hidden = !descriptor;
  if (descriptor) styles.show(descriptor, connected ? state : undefined, { busy, choose: chooseStyle });
  byId('intro').hidden = Boolean(descriptor);
  if (!descriptor) return;

  const badge = byId('install-state');
  badge.hidden = !connected;
  const shown = summary(state, descriptor);
  badge.textContent = shown;
  badge.dataset.tone = ['Installed', 'Update available'].includes(shown) ? 'good' :
    ['Restart required', 'Repair required', 'Turned off', 'Incomplete', 'Not started', 'Status unavailable']
      .includes(shown) ? 'bad' : '';
  const update = byId('update');
  releases.show(descriptor, { state: connected ? state : undefined, busy });
  const other = Boolean(descriptor.releases) && installed && releases.differs(descriptor, state.version);
  const repair = ['Repair required', 'Turned off', 'Incomplete'].includes(shown);
  // the chosen slot does not have the chosen version yet, or the package needs it again
  const takes = !state?.slots || slots.takes(descriptor, state, releases.chosen(descriptor), repair);
  slots.show(descriptor, connected ? state : undefined, { busy, choose: render,
    start: consent && (slot => operate('select-slot', slot)), remove: consent && removeSlot });
  // the version in use can also go into the other slot
  const spare = Boolean(state?.slots) && installed && !other && !repair && takes;
  const replace = other || spare || updates.has(selected);
  update.hidden = !installed || Boolean(descriptor.releases) && !(other && takes) && !spare;
  update.classList.toggle('primary', !spare);
  update.dataset.operation = replace ? 'replace' : 'check-update';
  update.textContent = spare || other && !releases.isUpdate(descriptor, state.version) ? 'Install selected version' :
    replace ? 'Update' : 'Check for updates';
  for (const action of actions) {
    const operation = action.dataset.operation;
    action.disabled = busy || !connected || (['install', 'replace', 'uninstall'].includes(operation) && !consent);
  }
  const older = shown === 'Older package';
  const restyle = installed && styles.differs(descriptor, state);
  const reinstall = installed && (repair || restyle || editedSettings.has(selected));
  // Reinstall repairs the version on the head unit; another version goes on with the button next to it
  byId('install').hidden = Boolean(state?.restartRequired || descriptor.payloadFolder === 'phone' && state?.error) ||
    installed && !older && (!reinstall || other);
  // another style replaces every file, so there is no update to look for
  // an install that was cut short may have files of two styles: only installing again helps
  if (older || restyle || descriptor.styles && !state?.flags?.armed) update.hidden = true;
  byId('uninstall').hidden = !installed;
  byId('uninstall').textContent = state?.slots ? 'Uninstall completely' : 'Uninstall';
  byId('install').textContent = older ? 'Update' : restyle ? 'Change style' : reinstall ? 'Reinstall' : 'Install';
  if (descriptor.releases && !releases.chosen(descriptor)) byId('install').disabled = update.disabled = true;
  // required engine values must be filled, by Detect control units or by hand, before an install
  const incomplete = descriptor.settingsFields?.some(f => f.required && !settingValues(descriptor)[f.key]);
  if (incomplete) byId('install').disabled = true;
  byId('install').title = incomplete ? 'Detect control units or enter the engine values first' : '';
}

// an update that was found belongs to the style it was looked for
function chooseStyle() {
  updates.delete(selected);
  if (checked) message();
  render();
}

// shown once, right after the disclaimer is accepted
function showSshNote() {
  const dialog = byId('ssh-note');
  return new Promise(resolve => {
    byId('ssh-note-ok').addEventListener('click', () => { dialog.close(); resolve(); }, { once: true });
    dialog.addEventListener('cancel', event => event.preventDefault());
    dialog.showModal();
  });
}

// each screen shows only its own controls; the hidden inputs are disabled so they cannot block the form
function renderConnection() {
  const view = connection.view();
  const [start, manual] = [view.screen === 'start', view.screen === 'manual'];
  byId('adapter-field').hidden = !start && !manual;
  byId('choices').hidden = !start;
  byId('back-to-start').hidden = start || connected;
  byId('address-field').hidden = byId('endpoint-fields').hidden = byId('ssh-check').hidden = !manual;
  byId('ssh-closed').hidden = !view.askToOpen;
  byId('password-field').hidden = !view.login;
  byId('connect').hidden = !view.login && !connected;
  byId('connect').textContent = connected ? 'Disconnect' : 'Connect';
  byId('connect').classList.toggle('primary', !connected);
  byId('additional-options').hidden = !view.close && !view.forceClose;
  byId('ssh-restore').hidden = !view.close;
  byId('ssh-force-close').hidden = !view.forceClose;

  for (const id of ['auto-connect', 'manual', 'back-to-start', 'ssh-check', 'connect']) byId(id).disabled = busy;
  byId('adapter').disabled = busy || connected;
  for (const id of ['host', 'port', 'user']) byId(id).disabled = busy || !manual;
  byId('password').disabled = busy || !view.login;
  byId('ssh-unlock').disabled = !view.canOpen;
  byId('ssh-restore').disabled = !view.canClose;
  byId('ssh-force-close').disabled = !view.canForceClose;
  byId('search').disabled = busy && !view.searching;
  byId('search').setAttribute('aria-busy', String(view.searching));
  byId('search').setAttribute('aria-label', view.searching ? 'Stop the search' : 'Find the head unit');
  byId('search').dataset.tip = view.searching ? 'Stop the search' : 'Find the head unit on ENET and clear the password';

  if (byId('host').value !== view.target.host) byId('host').value = view.target.host;
  if (byId('port').value !== view.target.port) byId('port').value = view.target.port;
  renderAdapters(view);
  const { state, text } = passing ?? view.status;
  byId('connection-state').dataset.state = state;
  byId('connection-state').textContent = text;
  moveFocus(view);
}

// redrawn only when the list changed, since a redraw closes an open drop-down
function renderAdapters({ adapters, adapter }) {
  const drawn = JSON.stringify(adapters);
  if (drawn !== shownAdapters) {
    shownAdapters = drawn;
    const linked = adapters.filter(entry => entry.linkLocal);
    byId('adapter').replaceChildren(new Option(linked.length === 1 ? 'Automatic (' + linked[0].name + ')' : 'Automatic', ''),
      ...adapters.map(entry => new Option(
        entry.name + ' · ' + entry.address + (entry.linkLocal ? '' : ' (no ENET address)'), entry.address)));
  }
  if (byId('adapter').value !== adapter) byId('adapter').value = adapter;
}

// the pressed button disappears with its screen, so the focus goes to the next thing to do there
function moveFocus({ screen, askToOpen }) {
  if (busy) return;
  const shown = askToOpen ? 'open' : screen;
  const before = shownScreen;
  shownScreen = shown;
  if (!before || before === shown) return;
  const next = { start: 'auto-connect', open: 'ssh-unlock', 'auto-unlocked': 'password',
    manual: before === 'open' ? 'password' : 'host' }[shown];
  const active = document.activeElement;
  // a control still in use keeps the focus
  if (next && (!active || active === document.body || active.disabled || !active.offsetParent)) byId(next).focus();
}

function fill(element, text, tone, detail = '') {
  const { title, advice } = tone === 'error' ? explainError(text) : { title: text, advice: detail };
  element.querySelector('strong').textContent = title;
  element.querySelector('span').textContent = advice;
  element.dataset.tone = tone;
  element.hidden = !text;
}

let checked = false;  // the message on show is the answer of Check for updates
function message(text = '', tone = '', detail = '') {
  checked = false;
  fill(byId('message'), text, tone, detail);
  byId('show-log').hidden = tone !== 'error';
}

function notice(text = '', tone = 'error', detail = '', key = null) {
  changedKey = key;
  byId('forget-key').hidden = !key;
  const element = byId('connection-notice');
  element.setAttribute('role', tone === 'error' ? 'alert' : 'status');
  fill(element, text, tone, detail);
}

// person, calendar and link outlines for the line under the app's name
const ICONS = {
  author: ['M12 12a4 4 0 1 0 0-8 4 4 0 0 0 0 8z', 'M4 21v-1a6 6 0 0 1 6-6h4a6 6 0 0 1 6 6v1'],
  updated: ['M4 6h16v14H4z', 'M4 10h16', 'M8 3v5', 'M16 3v5'],
  project: ['M10 14a4 4 0 0 0 5.7 0l3-3a4 4 0 0 0-5.7-5.7l-1 1', 'M14 10a4 4 0 0 0-5.7 0l-3 3a4 4 0 0 0 5.7 5.7l1-1'],
};

function linkButton(text, url) {
  const link = document.createElement('button');
  link.type = 'button';
  link.className = 'author';
  link.textContent = text;
  link.title = url.replace(/^https:\/\//, '');
  link.addEventListener('click', () => api.openLink(url).catch(error => message(error.message, 'error')));
  return link;
}

function icon(name) {
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('viewBox', '0 0 24 24');
  svg.setAttribute('aria-hidden', 'true');
  for (const d of ICONS[name]) {
    const path = document.createElementNS('http://www.w3.org/2000/svg', 'path');
    path.setAttribute('d', d);
    svg.append(path);
  }
  return svg;
}

function showMeta(app) {
  const meta = byId('app-meta');
  meta.replaceChildren();
  if (app.authors?.length) {
    const authors = document.createElement('span');
    authors.title = app.authors.length > 1 ? 'Authors' : 'Author';
    const names = document.createElement('span');
    names.className = 'names';
    authors.append(icon('author'), names);
    app.authors.forEach(({ name, github }, index) => {
      if (index) names.append(', ');
      names.append(linkButton(name, 'https://github.com/' + github));
    });
    meta.append(authors);
  }
  const date = releases.updated(app);
  if (date) {
    const updated = document.createElement('span');
    updated.append(icon('updated'), 'Last update ' + date);
    meta.append(updated);
  }
  if (app.project) {
    const project = document.createElement('span');
    project.append(icon('project'), linkButton('Project', app.project));
    meta.append(project);
  }
  meta.hidden = !meta.childElementCount;
}

function select(app) {
  byId('progress').hidden = true;
  if (selected === app.id) {
    selected = undefined;
    message();
    render();
    return;
  }
  selected = app.id;
  byId('app-name').textContent = app.name;
  byId('app-description').textContent = app.description;
  showMeta(app);
  byId('engine-warning').hidden = !app.engine;
  byId('engine-warning').textContent = app.engine ? 'Only for the ' + app.engine + ' engine' +
    (app.controlUnit ? ' (' + app.controlUnit + ')' : '') + '. It reads values from the engine control unit by DID, ' +
    'and those differ between control units.' : '';
  showSettings(app);
  byId('progress').hidden = true;
  message(states.get(selected)?.error, 'error');
  render();
}

function showProgress({ step, copied, part, total: files }) {
  // a late step event must not redraw the list after the operation has finished
  if (!busy) return;
  progress = step;
  const descriptor = apps.find(({ id }) => id === selected);
  const total = Math.max(files ?? descriptor.fileCount ?? 0, copied ?? 0);
  const steps = running === 'install' && descriptor.releases ? [...STEPS.download, ...STEPS.install] : STEPS[running];
  const active = steps.findIndex(([id]) => id === step);
  byId('steps').replaceChildren(...steps.map(([id, label], index) => {
    const item = document.createElement('li');
    item.textContent = id === 'download' && index === active ? label + ' (' + Math.floor((part ?? 0) * 100) + '%)' :
      id === 'copy' ? label + ' (' + (copied ?? (index < active ? total : 0)) + '/' + total + ')' : label;
    if (index < active) item.className = 'complete';
    if (index === active) item.setAttribute('aria-current', 'step');
    return item;
  }));
  const bar = step === 'download' ? (part ?? 0) * (running === 'download' ? 100 : 8) :
    BAR[running][active - (steps.length - STEPS[running].length)];
  byId('progress-bar').value = step === 'copy' ? bar + (copied ?? 0) * 43 / (total || 1) : bar;
  byId('progress').hidden = false;
}

function finishProgress() {
  for (const item of byId('steps').children) {
    item.className = 'complete';
    item.removeAttribute('aria-current');
  }
  byId('progress-bar').value = 100;
}

function appendLog(text) {
  const log = byId('log');
  log.append(document.createTextNode(text + '\n'));
  log.scrollTop = log.scrollHeight;
}

async function operate(operation, slot, version) {
  if (busy) return;
  busy = true;
  const replace = operation === 'replace';
  if (replace) operation = 'install';
  progress = null;
  running = operation === 'uninstall' ? 'uninstall' : 'install';
  message();
  byId('progress').hidden = true;
  render();
  const descriptor = apps.find(({ id }) => id === selected);
  try {
    const settings = operation === 'install' && descriptor?.settingsFields ? { dids: settingValues(descriptor) } : undefined;
    const args = { id: selected, operation, settings, version: version ?? releases.chosen(descriptor),
      slot: slot ?? slots.target(descriptor, appState()), style: styles.chosen(descriptor, appState()) };
    const result = await api.operate(args);
    if (operation === 'check-update') {
      if (result.current) updates.delete(selected);
      else updates.add(selected);
      message(result.current ? 'Up to date' : 'Update available', result.current ? 'good' : 'info', result.current ?
        'The head unit already has the version in this Apps Manager.' :
        'The head unit has a different version. Press Update to install the one in this Apps Manager.');
      checked = true;
    } else if (operation === 'install') {
      updates.delete(selected);
      editedSettings.delete(selected);
      styles.installed(descriptor);
      // the values just written are what the head unit has now
      updateState(descriptor, { ...(result ?? { installed: true, flags: { armed: true } }), ...settings,
        style: args.style });
      finishProgress();
      message('Installed', 'good', 'Restart the head unit.');
    } else if (operation === 'uninstall') {
      updates.delete(selected);
      updateState(descriptor, result ?? { installed: false, flags: {} });
      finishProgress();
      if (result?.restartRequired) {
        message('Restart required', 'info', 'Restart the NBT and reconnect to finish removal.');
      } else message('Uninstalled', 'good');
    } else if (operation === 'select-slot') {
      updateState(descriptor, result);
      message('Slot ' + slot.toUpperCase() + ' selected', 'good', result.running === slot ? '' : 'Restart the head unit.');
    } else if (operation === 'remove-slot') {
      updateState(descriptor, result);
      message('Uninstalled', 'good', 'Slot ' + slot.toUpperCase() + ' is empty now.');
    } else if (operation === 'status') {
      updateState(descriptor, result);
      message('Status refreshed', 'good');
    } else if (operation === 'logs') {
      message('Logs saved', 'good', 'Their folder is open now.');
    }
  } catch (error) {
    if ((operation === 'install' && ['copy', 'guard'].includes(progress)) || ['uninstall', 'select-slot', 'remove-slot', 'status'].includes(operation)) {
      updateState(descriptor, { error: error.message });
    }
    // an app can refuse to go: what the head unit has now decides which buttons stay
    if (operation === 'uninstall') {
      try {
        updateState(descriptor, await api.operate({ id: descriptor.id, operation: 'status' }));
      } catch { /* the error of the uninstall says more */ }
    }
    byId('progress').hidden = true;
    message(error.message, 'error');
  } finally {
    busy = false;
    if (descriptor?.releases && operation === 'install') await refreshReleases(descriptor, false);
    render();
  }
}

async function refreshReleases(app, refresh = true, asked = false) {
  releases.checking(app, refresh);
  render();
  try {
    // a quick answer would change the button back before anyone saw that it was pressed
    const [list] = await Promise.all([api.releases({ id: app.id, refresh }),
      new Promise(resolve => setTimeout(resolve, refresh ? 600 : 0))]);
    releases.update(app, list, asked);
  } catch (error) {
    appendLog('Error: ' + error.message);
    releases.update(app, { releases: [], problem: error.message }, asked);
  } finally {
    releases.checking(app, false);
  }
  if (selected === app.id) showMeta(app);
  render();
}

byId('release-version').addEventListener('change', event => {
  releases.choose(apps.find(({ id }) => id === selected), event.target.value);
  render();
});

byId('release-check').addEventListener('click', () => refreshReleases(apps.find(({ id }) => id === selected), true, true));

byId('release-download').addEventListener('click', async () => {
  if (busy) return;
  const app = apps.find(({ id }) => id === selected);
  busy = true;
  running = 'download';
  message();
  render();
  try {
    const version = releases.chosen(app);
    releases.update(app, await api.download({ id: app.id, version }));
    message('Downloaded', 'good', 'You can install ' + version + ' in the car without the internet.');
  } catch (error) {
    message(error.message, 'error');
  } finally {
    busy = false;
    byId('progress').hidden = true;
    render();
  }
});

function clearPassword() {
  form.elements.password.value = '';
}

function clearNotices() {
  passing = null;
  byId('restarted').hidden = true;
  notice();
}

const connection = createConnection({
  api,
  confirm: confirmed,
  ui: {
    isBusy: () => busy,
    isConnected: () => connected,
    begin(label) {
      clearNotices();
      busy = true;
      passing = { state: 'working', text: label };
      render();
    },
    progress(label) {
      passing = { state: 'working', text: label };
      renderConnection();
    },
    end() {
      busy = false;
      // a connection lost meanwhile stays on the status line
      if (passing?.state === 'working') passing = null;
      render();
    },
    notice, clearNotices, clearPassword, endSession: leaveSession,
    changed: () => render(),
  },
});

// whichever way a session ends, nothing read from that head unit stays
function endSession() {
  connected = false;
  states.clear();
  updates.clear();
  editedSettings.clear();
  userKeys.clear();
  connection.sessionEnded();
}

function leaveSession() {
  endSession();
  byId('progress').hidden = true;
  message();
}

form.addEventListener('input', ({ target }) => {
  if (busy || connected) return;
  if (['host', 'port'].includes(target.id)) connection.edit(target.id, target.value);
  else if (target.id === 'user') clearPassword();
  if (['user', 'password'].includes(target.id)) notice();
});

form.addEventListener('submit', event => {
  event.preventDefault();
  if (busy) return;
  // Enter in another field goes on to the empty password instead of signing in without one
  if (!connected && !byId('password').value && document.activeElement !== byId('connect')) {
    byId('password').focus();
    return;
  }
  connectOrDisconnect();
});

async function connectOrDisconnect() {
  if (!connected) return login();
  busy = true;
  render();
  try {
    await api.disconnect();
  } catch (error) {
    appendLog('Error: ' + error.message);
  } finally {
    busy = false;
    passing = null;
    leaveSession();
    render();
  }
}

async function login() {
  const options = connection.loginOptions({ user: byId('user').value, password: byId('password').value });
  if (!options) return;
  clearPassword();
  clearNotices();
  busy = true;
  passing = { state: 'working', text: 'Connecting…' };
  byId('progress').hidden = true;
  message();
  render();
  try {
    if (!await connection.confirmLogin()) return;
    const result = await api.connect(options);
    states.clear();
    updates.clear();
    editedSettings.clear();
    userKeys.clear();
    for (const [id, state] of Object.entries(result)) states.set(id, state);
    connected = true;
    connection.sessionStarted(options.host);
    if (appState()?.error) message(appState().error, 'error');
  } catch (error) {
    states.clear();
    updates.clear();
    connection.loginFailed(error.message, options);
  } finally {
    options.password = '';
    busy = false;
    passing = null;
    render();
  }
  // a failed detection never counts as a failed connection
  if (connected) runDetect();
}

function confirmed(name) {
  const dialog = byId(name + '-confirm');
  return new Promise(resolve => {
    const finish = answer => {
      byId(name + '-cancel').onclick = byId(name + '-confirm-button').onclick = dialog.oncancel = null;
      dialog.close();
      resolve(answer);
    };
    byId(name + '-cancel').onclick = () => finish(false);
    byId(name + '-confirm-button').onclick = () => finish(true);
    dialog.oncancel = event => { event.preventDefault(); finish(false); };
    dialog.showModal();
  });
}

async function runDetect() {
  if (busy || !connected) return;
  busy = true;
  render();
  try {
    await window.controlUnits.run();
  } finally {
    busy = false;
    render();
  }
}

byId('detect').addEventListener('click', runDetect);

byId('forget-key').addEventListener('click', async () => {
  await connection.forgetKey(changedKey);
  if (byId('password').offsetParent) byId('password').focus();
});
byId('auto-connect').addEventListener('click', connection.autoConnect);
byId('manual').addEventListener('click', connection.manual);
byId('back-to-start').addEventListener('click', connection.back);
byId('ssh-check').addEventListener('click', connection.check);
byId('search').addEventListener('click', connection.search);
byId('ssh-unlock').addEventListener('click', connection.open);
byId('ssh-restore').addEventListener('click', connection.close);
byId('ssh-force-close').addEventListener('click', connection.forceClose);
byId('adapter').addEventListener('change', event => connection.selectAdapter(event.target.value));
// Windows gives a newly plugged ENET port its 169.254 address only after a while, so opening the list reads it again
byId('adapter').addEventListener('pointerdown', connection.refreshAdapters);
byId('adapter').addEventListener('focus', connection.refreshAdapters);

async function removeSlot(slot) {
  const entries = appState().slots;
  const [removed, kept] = [entries.find(entry => entry.slot === slot), entries.find(entry => entry.slot !== slot)];
  byId('slot-title').textContent = 'Uninstall the version in slot ' + slot.toUpperCase() + '?';
  byId('slot-removed').textContent = slots.text(removed) + ' is deleted from the head unit.';
  byId('slot-kept').textContent = slots.text(kept) + ' in slot ' + kept.slot.toUpperCase() + ' stays.';
  byId('slot-confirm-button').textContent = 'Uninstall';
  if (await confirmed('slot')) operate('remove-slot', slot);
}

// asked only when the install would leave the same version in both slots
async function confirmReplace(app, version) {
  const lost = slots.lost(app, appState(), version);
  if (!lost) return true;
  byId('slot-title').textContent = 'Replace the version in slot ' + lost.slot.toUpperCase() + '?';
  byId('slot-removed').textContent = slots.text(lost) + ' is deleted from the head unit.';
  byId('slot-kept').textContent = 'Both slots then have ' + version + ', with no other version to go back to.';
  byId('slot-confirm-button').textContent = 'Replace';
  return confirmed('slot');
}

function confirmUninstall() {
  const app = apps.find(({ id }) => id === selected);
  byId('uninstall-title').textContent = 'Uninstall ' + app.name + (appState().slots ? ' completely?' : '?');
  byId('uninstall-slots').hidden = app.payloadFolder !== 'phone';
  byId('uninstall-one').hidden = !slots.removable(appState());
  byId('uninstall-versions').replaceChildren(...slots.lines(appState()).map(text => {
    const item = document.createElement('li');
    item.textContent = text;
    return item;
  }));
  return confirmed('uninstall');
}

byId('restart').addEventListener('click', async () => {
  if (busy || !connected || !await confirmed('restart')) return;
  busy = true;
  notice();
  passing = { state: 'working', text: 'Restarting…' };
  render();
  try {
    await api.restart();
    passing = null;
    leaveSession();
    byId('restarted').hidden = false;
  } catch (error) {
    if (connected) passing = null;
    notice(!connected && !error.message.includes('not confirmed') ?
      'Restart not confirmed. Reconnect and check before trying again.' : error.message);
  } finally {
    busy = false;
    render();
  }
});

// the app picture at full size over a darkened window; a click anywhere or Esc closes it
byId('app-image').addEventListener('click', () => {
  const viewer = byId('viewer');
  byId('viewer-image').src = byId('app-image').src;
  byId('viewer-image').alt = byId('app-image').alt;
  viewer.showModal();
});
byId('viewer').addEventListener('click', () => byId('viewer').close());

byId('back').addEventListener('click', () => {
  const app = apps.find(({ id }) => id === selected);
  if (app && !busy) select(app);
});

for (const close of document.querySelectorAll('.close')) {
  close.addEventListener('click', () => {
    close.parentElement.hidden = true;
  });
}

// over the dimmed buttons, a note next to the pointer says why they cannot be used yet
const buttons = byId('actions').querySelector('.buttons');
const tip = byId('cursor-tip');
buttons.addEventListener('pointermove', event => {
  tip.hidden = connected || busy;
  tip.style.left = event.clientX + 14 + 'px';
  tip.style.top = event.clientY + 18 + 'px';
});
buttons.addEventListener('pointerleave', () => {
  tip.hidden = true;
});

byId('download-logs').addEventListener('click', async () => {
  if (busy) return;
  busy = true;
  notice();
  passing = { state: 'working', text: 'Downloading logs…' };
  render();
  try {
    await api.downloadLogs();
  } catch (error) {
    notice(error.message);
  } finally {
    busy = false;
    if (connected) passing = null;
    render();
  }
});

byId('open-logs').addEventListener('click', () => api.openLogs().catch(error => notice(error.message)));

byId('show-log').addEventListener('click', () => {
  byId('log-panel').open = true;
  byId('log-panel').scrollIntoView({ behavior: 'smooth', block: 'end' });
});

api.onSearchProgress(({ checked, total }) => {
  if (!connection.view().searching) return;
  passing = { state: 'working', text: 'Searching… ' + Math.floor(checked * 100 / total) + '%' };
  renderConnection();
});

for (const action of actions) {
  action.addEventListener('click', async () => {
    const { operation } = action.dataset;
    if (!['install', 'replace'].includes(operation)) {
      if (operation !== 'uninstall' || await confirmUninstall()) operate(operation);
      return;
    }
    // a version check that ends while the question is open can change the choice, so what was asked is installed
    const app = apps.find(({ id }) => id === selected);
    const [slot, version] = [slots.target(app, appState()), releases.chosen(app)];
    if (await confirmReplace(app, version)) operate(operation, slot, version);
  });
}

api.onProgress(showProgress);
api.onLog(appendLog);
api.onDisconnect(() => {
  for (const name of ['slot', 'uninstall', 'restart', 'ssh-restore']) {
    if (byId(name + '-confirm').open) byId(name + '-cancel').click();
  }
  endSession();
  passing = { state: 'error', text: 'Connection lost' };
  notice('SSH error: Connection lost.');
  render();
});

const ENGINE_TIP = 'These apps read data straight from the engine control unit, which differs between engines. ' +
  'They work only with the one named here.';


function savedSettings(app) {
  const saved = states.get(app.id)?.dids ?? {};
  return Object.fromEntries(app.settingsFields.map(({ key, value }) => [key, saved[key] ?? value]));
}

function fillSettings(app, values) {
  for (const input of byId('settings-fields').querySelectorAll('input, select')) {
    if (input.name in values && input.value !== values[input.name]) input.value = values[input.name];
  }
}

function settingValues(app) {
  const values = {};
  for (const input of byId('settings-fields').querySelectorAll('input, select')) values[input.name] = input.value.trim();
  return app.settingsFields.every(({ key }) => key in values) ? values :
    Object.fromEntries(app.settingsFields.map(({ key, value }) => [key, value]));
}

function showSettings(app) {
  const fields = byId('settings-fields');
  byId('settings').hidden = !app.settingsFields;
  byId('settings-title').textContent = app.settingsTitle ?? 'Engine control unit values';
  byId('settings-note').textContent = app.settingsNote ??
    'Used for the next install or update. Change them only if you know your control unit\'s DIDs.';
  fields.replaceChildren();
  if (!app.settingsFields) return;
  const current = editedSettings.get(app.id) ?? savedSettings(app);
  for (const field of app.settingsFields) {
    const label = document.createElement('label');
    const title = document.createElement('span');
    title.className = 'label';
    const hint = document.createElement('span');
    hint.className = 'hint';
    hint.tabIndex = 0;
    hint.setAttribute('aria-label', 'About ' + field.label);
    hint.dataset.tip = field.tip;
    title.append(field.label, hint);
    // a field with options is a choice, such as a control unit table
    const input = document.createElement(field.options ? 'select' : 'input');
    for (const option of field.options ?? []) input.append(new Option(option.label, option.value));
    input.name = field.key;
    input.value = current[field.key] ?? field.value;
    if (!field.options) {
      input.spellcheck = false;
      input.autocomplete = 'off';
    }
    input.addEventListener(field.options ? 'change' : 'input', () => {
      editedSettings.set(app.id, settingValues(app));
      userKeys.set(app.id, new Set([...(userKeys.get(app.id) ?? []), field.key]));
      showDetected(app);
      render();
    });
    label.append(title, input);
    fields.append(label);
  }
  showDetected(app);
  showProfileChoice(app);
}

function showProfileChoice(app) {
  const select = byId('settings-profile');
  byId('settings-profile-label').hidden = !app.profileChoices?.length;
  select.replaceChildren(select.options[0]);
  select.value = '';
  for (const [index, choice] of (app.profileChoices ?? []).entries()) {
    select.append(new Option(choice.name + ' (' + choice.table + ')', String(index)));
  }
  select.onchange = () => {
    // the placeholder keeps the values in the form
    if (busy || select.value === '') return;
    const choice = app.profileChoices[Number(select.value)];
    if (!choice) return;
    // a profile sets the control unit values; other fields, such as the units, keep what is in the form
    editedSettings.set(app.id, { ...settingValues(app), ...choice.settings });
    userKeys.set(app.id, new Set([...(userKeys.get(app.id) ?? []), ...Object.keys(choice.settings)]));
    fillSettings(app, choice.settings);
    render();
  };
}

// the values of the detected control unit, offered and never applied without a click
function showDetected(app) {
  const note = byId('settings-detected');
  const suggestion = window.controlUnits.suggestions?.[app.id];
  note.hidden = !suggestion;
  if (!suggestion) return;
  const used = Object.entries(suggestion.settings).every(([key, value]) => settingValues(app)[key] === value);
  note.querySelector('span').textContent = (used ? 'Using the values of the detected ' : 'Detected ') + suggestion.name +
    ' (table ' + suggestion.table + ')' + (used ? '.' : ': ' + Object.values(suggestion.settings).join(' '));
  note.querySelector('button').hidden = used;
  note.querySelector('button').onclick = () => {
    if (busy) return;
    editedSettings.set(app.id, { ...settingValues(app), ...suggestion.settings });
    // only the fields the suggestion set give up their typed values
    const kept = [...(userKeys.get(app.id) ?? [])].filter(key => !(key in suggestion.settings));
    userKeys.set(app.id, new Set(kept));
    fillSettings(app, suggestion.settings);
    showDetected(app);
    render();
  };
}

// detected values replace only defaults: a value typed here or one an install left on the NBT that differs from the
// default keeps the whole suggestion back, so it is offered with its button and never mixed into custom values
document.addEventListener('control-units', () => {
  for (const [id, suggestion] of Object.entries(window.controlUnits.suggestions ?? {})) {
    const app = apps.find(entry => entry.id === id);
    if (!app?.settingsFields) continue;
    const manual = userKeys.get(id) ?? new Set();
    const saved = states.get(id)?.dids ?? {};
    const defaults = Object.fromEntries(app.settingsFields.map(({ key, value }) => [key, value]));
    const kept = key => manual.has(key) || (saved[key] != null && saved[key] !== defaults[key]);
    if (Object.keys(suggestion.settings).some(kept)) continue;
    editedSettings.set(id, { ...(editedSettings.get(id) ?? savedSettings(app)), ...suggestion.settings });
  }
  const app = apps.find(({ id }) => id === selected);
  if (app?.settingsFields) {
    fillSettings(app, editedSettings.get(app.id) ?? savedSettings(app));
    showDetected(app);
  }
});

byId('settings-reset').addEventListener('click', () => {
  const app = apps.find(({ id }) => id === selected);
  if (!app?.settingsFields || busy) return;
  // the defaults count as typed values, so the next install writes them
  const defaults = Object.fromEntries(app.settingsFields.map(({ key, value }) => [key, value]));
  editedSettings.set(app.id, defaults);
  userKeys.set(app.id, new Set(Object.keys(defaults)));
  fillSettings(app, defaults);
  showDetected(app);
  render();
});

function engineLabel({ engine, controlUnit }) {
  return engine + ' only' + (controlUnit ? ' (' + controlUnit + ')' : '');
}

// apps tied to one engine control unit get their own section, one per engine, after the general apps
function engineList(engine) {
  const lists = byId('engine-lists');
  const found = [...lists.children].find(section => section.dataset.engine === engine);
  if (found) return found.querySelector('.cards');
  const section = document.createElement('section');
  section.className = 'app-list';
  section.dataset.engine = engine;
  const title = document.createElement('h2');
  const hint = document.createElement('span');
  hint.className = 'hint';
  hint.tabIndex = 0;
  hint.setAttribute('aria-label', 'Why only this engine');
  hint.dataset.tip = ENGINE_TIP;
  title.append(engine, hint);
  const cards = document.createElement('div');
  cards.className = 'cards';
  section.append(title, cards);
  lists.append(section);
  return cards;
}

api.initialize().then(async settings => {
  consent = settings.consent;
  document.title = 'myNBT Apps Manager ' + settings.version;
  byId('version').textContent = 'v' + settings.version;
  connection.setDefault(settings.host);
  connection.refreshAdapters();
  apps = settings.apps;
  for (const app of apps) {
    const card = document.createElement('button');
    card.type = 'button';
    card.className = 'app-card';
    card.dataset.id = app.id;
    const image = document.createElement('img');
    image.src = app.image;
    image.alt = '';
    const name = document.createElement('strong');
    name.textContent = app.name;
    const about = document.createElement('span');
    about.textContent = app.description;
    const status = document.createElement('span');
    status.className = 'app-status badge';
    card.append(image, name, about, status);
    card.addEventListener('click', () => select(app));
    (app.engine ? engineList(engineLabel(app)) : picker).append(card);
  }
  render();
  for (const app of apps.filter(entry => entry.releases)) refreshReleases(app);
  window.managerUpdate.start(settings.version, on => { busy = on; render(); });
  if (!consent) {
    await window.disclaimer.askOnce(byId('disclaimer'), checks => api.consent({ checks }));
    consent = true;
    await showSshNote();
    render();
  }
}).catch(error => {
  appendLog('Error: ' + error.message);
  byId('log-panel').open = true;
});
