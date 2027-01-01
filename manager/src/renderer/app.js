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
let apps = [];
let selected;
let connected = false;
let consent = false;
let busy = false;
let progress;
// Update all and the check after Connect: what is under way, or how it ended
let report = null;
// the apps ticked to install or uninstall together; null while not selecting
let picked = null;
// a passing status over the one the connection screen derives: work under way, or a lost connection
let passing = null;
// the login refused for a changed key, while its notice is up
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
  // a newer Manager brings newer apps, so their updates show only once it runs
  return app && !window.managerUpdate.newer() && (updates.has(app.id) || releases.state(app, state.version) === 'older') ?
    'Update available' : 'Installed';
}

const installable = app => summary(states.get(app.id), app) === 'Not installed' &&
  (!app.releases || Boolean(releases.chosen(app)));

// what has an Uninstall button on its own page
const removable = app => {
  const state = states.get(app.id);
  return Boolean(state?.installed && !state.error && !state.restartRequired);
};
const selectable = app => installable(app) || removable(app);

const pending = () => apps.filter(app => ['Update available', 'Older package'].includes(summary(states.get(app.id), app)));

function render() {
  window.managerUpdate.show(busy);
  const descriptor = apps.find(({ id }) => id === selected);
  const state = appState();
  const installed = connected && state?.installed === true;
  for (const card of document.querySelectorAll('.app-card')) {
    const app = apps.find(({ id }) => id === card.dataset.id);
    const status = summary(states.get(app.id), app);
    styles.setPicture(card.querySelector('img'), styles.tile(withPreview(app), variantOf(app, chosenSettings(app))));
    const label = card.querySelector('.app-status');
    // every tile would say Not connected, so the status appears only with a head unit
    label.textContent = connected ? status : '';
    label.dataset.tone = ['Installed', 'Update available'].includes(status) ? 'good' :
      ['Restart required', 'Repair required', 'Turned off', 'Incomplete', 'Not started'].includes(status) ? 'bad' : '';
    card.disabled = busy || Boolean(picked) && !selectable(app);
    card.classList.toggle('pickable', Boolean(picked) && selectable(app));
    if (picked) card.setAttribute('aria-pressed', String(picked.has(app.id)));
    else card.removeAttribute('aria-pressed');
  }
  showSelect();
  renderConnection();
  showUpdateAll();
  byId('restart').hidden = byId('download-logs').hidden = byId('detect').hidden = !connected;
  if (!connected) window.controlUnits.clear();
  for (const input of settingInputs()) input.disabled = busy;
  if (descriptor?.settingsFields) {
    fillSettings(descriptor, chosenSettings(descriptor));
    showSettingStates(descriptor);
  }
  byId('restart').disabled = byId('download-logs').disabled = byId('detect').disabled = busy;
  byId('app').hidden = !descriptor;
  if (descriptor) {
    hidePetrolOnly(descriptor);
    const variant = variantOf(descriptor, chosenSettings(descriptor));
    styles.show(withPreview(descriptor), connected ? state : undefined, { busy, choose: chooseLook, variant });
    languages.show(descriptor, connected ? state : undefined, { busy, choose: chooseLook });
    byId('settings').hidden = !descriptor.settingsFields && byId('languages').hidden;
  }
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
  const translate = installed && languages.differs(descriptor, state);
  // the head unit has the version for the other kind of gearbox or engine
  const refit = installed && variantOf(descriptor, chosenSettings(descriptor)) !==
    variantOf(descriptor, savedSettings(descriptor));
  const reinstall = installed && (repair || restyle || translate || editedSettings.has(selected));
  // Reinstall repairs the version on the head unit; another version goes on with the button next to it
  byId('install').hidden = Boolean(state?.restartRequired || descriptor.payloadFolder === 'phone' && state?.error) ||
    installed && !older && (!reinstall || other);
  // another style, language, gearbox or engine replaces the files, so there is no update to look for
  // an install that was cut short may have files of two styles: only installing again helps
  if (older || restyle || translate || refit || descriptor.styles && !state?.flags?.armed) update.hidden = true;
  byId('uninstall').hidden = !installed;
  byId('uninstall').textContent = state?.slots ? 'Uninstall completely' : 'Uninstall';
  byId('install').textContent = older ? 'Update' : restyle ? 'Change style' : translate ? 'Change language' :
    reinstall ? 'Reinstall' : 'Install';
  if (descriptor.releases && !releases.chosen(descriptor)) byId('install').disabled = update.disabled = true;
}

// an answer of Check for updates was about the look from before
function chooseLook() {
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
  byId('password-field').hidden = !view.password;
  byId('connect').hidden = !view.login && !connected;
  byId('connect').textContent = connected ? 'Disconnect' : 'Connect';
  byId('connect').classList.toggle('primary', !connected);
  byId('additional-options').hidden = !connected && !view.close && !view.forceClose;
  window.headUnitOptions.show({ connected, busy, consent });
  byId('ssh-restore').hidden = !view.close;
  byId('ssh-force-close').hidden = !view.forceClose;

  for (const id of ['auto-connect', 'manual', 'back-to-start', 'ssh-check', 'connect']) byId(id).disabled = busy;
  byId('adapter').disabled = busy || connected;
  for (const id of ['host', 'port', 'user']) byId(id).disabled = busy || !manual;
  byId('password').disabled = busy || !view.password;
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
function moveFocus({ screen, askToOpen, password, target }) {
  if (busy) return;
  const shown = askToOpen ? 'open' : screen === 'auto-unlocked' && password ? 'auto-password' : screen;
  const before = shownScreen;
  shownScreen = shown;
  if (!before || before === shown) return;
  const next = { start: 'auto-connect', open: 'ssh-unlock', 'auto-unlocked': 'connect', 'auto-password': 'password',
    manual: before === 'open' || target.hostFrom === 'scan' ? 'password' : 'host' }[shown];
  const active = document.activeElement;
  // a control still in use keeps the focus, except Connect when the password is asked for after all
  if (next && (!active || active === document.body || active.disabled || !active.offsetParent ||
    shown === 'auto-password' && active === byId('connect'))) byId(next).focus();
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

function notice(text = '', tone = 'error', detail = '') {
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
  const descriptor = apps.find(({ id }) => id === selected);
  // Update all runs from the home screen and has a bar of its own
  if (!busy) return;
  progress = step;
  if (!descriptor) return;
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
  report = null;
  const replace = operation === 'replace';
  if (replace) operation = 'install';
  progress = null;
  running = operation === 'uninstall' ? 'uninstall' : 'install';
  message();
  byId('progress').hidden = true;
  render();
  const descriptor = apps.find(({ id }) => id === selected);
  // what a repair after an error installs with
  let kept = { dids: appState()?.dids, language: appState()?.language };
  try {
    const settings = operation === 'install' && descriptor?.settingsFields ? { dids: settingValues(descriptor) } : undefined;
    const args = { id: selected, operation, settings, version: version ?? releases.chosen(descriptor),
      slot: slot ?? slots.target(descriptor, appState()), style: styles.chosen(descriptor, appState()),
      language: languages.chosen(descriptor, appState()) };
    if (operation === 'install') kept = { ...settings, language: args.language };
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
        style: args.style, language: args.language });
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
      updateState(descriptor, { ...kept, error: error.message });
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

// an update keeps what the head unit has, not what was picked in the window and never installed
function asOnUnit(app) {
  const state = states.get(app.id);
  const detected = window.controlUnits.suggestions?.[app.id]?.settings;
  return { id: app.id, version: releases.newest(app), slot: slots.target(app, state),
    settings: app.settingsFields && { dids: window.updateAll.keptSettings(app.settingsFields, state.dids, detected) },
    style: app.styles && (state.style ?? app.styles[0].id), language: state.language ?? 'en' };
}

function showUpdateAll() {
  const manager = window.managerUpdate;
  // an Update all under way goes on, also when the newer Manager is heard of only now
  const held = manager.newer() && !report;
  window.updateAll.show(report, { connected, held, offer: !manager.open(), count: held ? 0 : pending().length,
    disabled: busy || !consent });
}

async function eachApp(list, title, run) {
  busy = true;
  const result = await window.updateAll.inTurn(list, run, {
    going: () => connected,
    before: (app, index) => {
      report = { title: title + ' ' + (index + 1) + ' of ' + list.length, text: app.name, part: index / list.length };
      render();
    },
  });
  busy = false;
  return result;
}

async function checkAll() {
  await window.managerUpdate.answered;
  if (busy || !connected || window.managerUpdate.newer()) return;
  const installed = apps.filter(app => !app.releases && summary(states.get(app.id), app) === 'Installed');
  const { failed } = await eachApp(installed, 'Checking for updates:', async app => {
    const { current } = await api.operate({ ...asOnUnit(app), operation: 'check-update' });
    if (!current) updates.add(app.id);
  });
  report = connected && failed.length ? { title: 'Could not check ' + window.updateAll.many(failed.length),
    text: failed.map(({ app, error }) => app.name + ': ' + error.message).join(' ') } : null;
  render();
}

// what Install on the app's own page would send
function asShown(app) {
  const state = states.get(app.id);
  return { id: app.id, version: releases.chosen(app), slot: slots.target(app, state),
    settings: app.settingsFields && { dids: chosenSettings(app) }, style: styles.chosen(app, state),
    language: languages.chosen(app, state) };
}

async function installOne(app, args) {
  try {
    const result = await api.operate({ ...args, operation: 'install' });
    updates.delete(app.id);
    editedSettings.delete(app.id);
    styles.installed(app);
    updateState(app, { ...(result ?? { installed: true, flags: { armed: true } }), ...args.settings,
      style: args.style, language: args.language });
    if (app.releases) await refreshReleases(app, false);
  } catch (error) {
    // a copy that stopped half way has to show as what it is now
    try {
      updateState(app, await api.operate({ id: app.id, operation: 'status' }));
    } catch {
      updateState(app, { error: error.message });
    }
    throw error;
  }
}

async function uninstallOne(app) {
  try {
    const result = await api.operate({ id: app.id, operation: 'uninstall' });
    updates.delete(app.id);
    updateState(app, result ?? { installed: false, flags: {} });
  } catch (error) {
    // an app can refuse to go: what the head unit has now decides what it shows
    try {
      updateState(app, await api.operate({ id: app.id, operation: 'status' }));
    } catch { /* the error of the uninstall says more */ }
    throw error;
  }
}

const installEach = (list, doing, did, args) => changeEach(list, doing, did, app => installOne(app, args(app)));

async function changeEach(list, doing, did, run) {
  if (busy || !connected || !consent) return;
  message();
  const { done, failed } = await eachApp(list, doing, run);
  const { many } = window.updateAll;
  const title = [done.length && many(done.length) + ' ' + did, failed.length && many(failed.length) + ' failed'];
  // a removal finishes only when the Manager connects again after the restart
  const next = done.some(app => states.get(app.id)?.restartRequired) ?
    'Restart the NBT and reconnect to finish removal.' : 'Restart the head unit.';
  const text = [done.length && next,
    ...failed.map(({ app, error }) => app.name + ': ' + error.message)];
  report = connected ? { title: title.filter(Boolean).join(', '), text: text.filter(Boolean).join(' ') } : null;
  render();
}

byId('update-all-start').addEventListener('click', () => {
  if (!window.managerUpdate.newer()) return installEach(pending(), 'Updating', 'updated', asOnUnit);
  window.managerUpdate.offerAgain();
  render();
});

function showSelect() {
  const free = apps.filter(selectable);
  if (!connected) picked = null;
  byId('select-apps').hidden = !connected || !(picked || free.length);
  byId('select-apps').textContent = picked ? 'Cancel' : 'Select apps';
  byId('select-apps').disabled = busy || !consent;
  byId('select-bar').hidden = !picked;
  if (!picked) return;
  const ticked = free.filter(app => picked.has(app.id));
  const [adding, removing] = [ticked.filter(installable).length, ticked.filter(removable).length];
  byId('select-count').textContent = window.updateAll.many(ticked.length) + ' selected';
  byId('select-all').disabled = busy || ticked.length === free.length;
  byId('select-install').disabled = busy || !adding;
  byId('select-install').textContent = adding ? 'Install ' + adding : 'Install';
  byId('select-remove').hidden = !removing;
  byId('select-remove').disabled = busy;
  byId('select-remove').textContent = 'Uninstall ' + removing;
}

byId('select-apps').addEventListener('click', () => {
  picked = picked ? null : new Set();
  render();
});

byId('select-all').addEventListener('click', () => {
  picked = new Set(apps.filter(selectable).map(app => app.id));
  render();
});

byId('select-install').addEventListener('click', () => {
  const list = apps.filter(app => picked.has(app.id) && installable(app));
  picked = null;
  // the progress shows above the list
  byId('intro').parentElement.scrollTo(0, 0);
  installEach(list, 'Installing', 'installed', asShown);
});

byId('select-remove').addEventListener('click', async () => {
  const list = apps.filter(app => picked.has(app.id) && removable(app));
  byId('remove-title').textContent = 'Uninstall ' + window.updateAll.many(list.length) + '?';
  byId('remove-list').replaceChildren(...list.map(app => {
    const item = document.createElement('li');
    item.textContent = app.name + (states.get(app.id).slots ? ' (both slots)' : '');
    return item;
  }));
  if (!await confirmed('remove') || !connected) return;
  picked = null;
  byId('intro').parentElement.scrollTo(0, 0);
  changeEach(list, 'Uninstalling', 'uninstalled', uninstallOne);
});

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
  arrange();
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
    // the web interface's own user, unless an earlier login named another
    foundOverWifi() {
      if (byId('user').value === 'root') byId('user').value = 'admin';
    },
  },
});

// whichever way a session ends, nothing read from that head unit stays
function endSession() {
  connected = false;
  states.clear();
  updates.clear();
  report = null;
  editedSettings.clear();
  window.headUnitOptions.clear();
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
  if (connection.view().password && !byId('password').value && document.activeElement !== byId('connect')) {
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
  const byHand = connection.view().screen === 'manual';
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
    for (const [id, state] of Object.entries(result)) states.set(id, state);
    for (const [id, typed] of [...editedSettings]) {
      const app = apps.find(entry => entry.id === id);
      const values = keepChosen(typed, savedSettings(app), defaultSettings(app));
      if (values) editedSettings.set(id, values);
      else editedSettings.delete(id);
    }
    connected = true;
    if (byHand) {
      window.lastLogin.keep(localStorage, options);
      connection.remember(options);
    }
    connection.sessionStarted(options.host);
    if (appState()?.error) message(appState().error, 'error');
    await window.headUnitOptions.read();
  } catch (error) {
    states.clear();
    updates.clear();
    connection.loginFailed(error.message);
  } finally {
    options.password = '';
    busy = false;
    passing = null;
    render();
  }
  // a failed detection never counts as a failed connection
  if (!connected) return;
  await runDetect();
  await checkAll();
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

window.headUnitOptions.onChange(async save => {
  busy = true;
  const saved = save();
  render();
  await saved;
  busy = false;
  render();
});

async function thenSignIn(step) {
  await step();
  if (connection.signsIn()) await login();
}

byId('auto-connect').addEventListener('click', () => thenSignIn(connection.autoConnect));
byId('manual').addEventListener('click', connection.manual);
byId('back-to-start').addEventListener('click', connection.back);
byId('ssh-check').addEventListener('click', connection.check);
byId('search').addEventListener('click', connection.search);
byId('ssh-unlock').addEventListener('click', () => thenSignIn(connection.open));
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
  for (const name of ['slot', 'uninstall', 'remove', 'restart', 'ssh-restore']) {
    if (byId(name + '-confirm').open) byId(name + '-cancel').click();
  }
  endSession();
  passing = { state: 'error', text: 'Connection lost' };
  notice('SSH error: Connection lost.');
  render();
});

const ENGINE_TIP = 'These apps read data straight from the engine control unit, which differs between engines. ' +
  'They work only with the one named here.';


// the preview words of the chosen options; the choices a diesel does not have neither show nor count
function chosenWords(app) {
  const values = chosenSettings(app);
  const word = ({ key, options }) => options?.find(option => option.value === values[key])?.preview;
  const diesel = app.settingsFields.some(field => word(field) === 'diesel');
  return app.settingsFields.filter(field => !(diesel && field.petrolOnly)).map(word).filter(Boolean);
}

// an app with previews has its own picture for every combination of choices
function withPreview(app) {
  return app.previews ? { ...app, image: app.previews[chosenWords(app).join('+')] ?? app.image } : app;
}

// a diesel has no use for what only a petrol engine has
function hidePetrolOnly(app) {
  if (!app.settingsFields) return;
  const diesel = chosenWords(app).includes('diesel');
  for (const { key } of app.settingsFields.filter(field => field.petrolOnly)) {
    const input = byId('settings-fields').querySelector('select[name="' + key + '"]');
    if (input) input.parentElement.hidden = diesel;
  }
}

function savedSettings(app) {
  const saved = states.get(app.id)?.dids ?? {};
  return Object.fromEntries((app.settingsFields ?? []).map(({ key, value }) => [key, saved[key] ?? value]));
}

const defaultSettings = app => Object.fromEntries(app.settingsFields.map(({ key, value }) => [key, value]));
const chosenSettings = app => editedSettings.get(app.id) ?? savedSettings(app);

// which other version of the app the chosen control units ask for
function variantOf(app, settings) {
  if (app.styles?.[0].manualImage && settings['18'] === 'manual') return 'manual';
  return app.styles?.[0].dieselImage && /^D\d/.test(settings['12']) ? 'diesel' : '';
}

const settingInputs = () => byId('settings-fields').querySelectorAll('select, input');
const amountOf = (app, key) => app.settingsFields.find(field => field.key === key)?.amount;

function fillSettings(app, values) {
  for (const input of settingInputs()) {
    // a redraw must not take away what is being typed
    if (!(input.name in values) || (input === document.activeElement && amountOf(app, input.name))) continue;
    const value = amountOf(app, input.name) ? window.amount.show(values[input.name]) : values[input.name];
    if (input.value !== value) input.value = value;
  }
}

function settingValues(app) {
  const values = {};
  for (const input of settingInputs()) {
    values[input.name] = amountOf(app, input.name) ? window.amount.read(input.value) : input.value;
  }
  return app.settingsFields.every(({ key }) => key in values) ? values :
    Object.fromEntries(app.settingsFields.map(({ key, value }) => [key, value]));
}

// one row of the table: the name with a short tip, the choice, and what is known about it
function settingRow(app, field, value) {
  const row = document.createElement('div');
  row.className = 'setting';
  row.dataset.key = field.key;
  const label = document.createElement('label');
  const hint = document.createElement('span');
  hint.className = 'hint';
  hint.tabIndex = 0;
  hint.setAttribute('aria-label', 'About ' + field.label);
  hint.dataset.tip = field.tip;
  label.append(field.label, hint);
  const input = field.amount ? window.amount.input(field) : document.createElement('select');
  for (const option of field.options ?? []) input.append(new Option(option.label, option.value));
  input.name = field.key;
  input.id = 'setting-' + field.key;
  label.htmlFor = input.id;
  input.value = field.amount ? window.amount.show(value) : value;
  input.addEventListener('change', () => changeSettings(app, settingValues(app)));
  const state = document.createElement('span');
  state.className = 'setting-state';
  state.setAttribute('role', 'status');
  row.append(label, input, state);
  return row;
}

function changeSettings(app, values) {
  editedSettings.set(app.id, values);
  // an answer of Check for updates was about the values from before
  if (checked) message();
  render();
}

function showSettings(app) {
  const current = app.settingsFields && chosenSettings(app);
  byId('settings-fields').replaceChildren(...(app.settingsFields ?? []).map(field =>
    settingRow(app, field, current[field.key] ?? field.value)));
}

function useDetectedButton(app, key, table, text) {
  const button = document.createElement('button');
  button.type = 'button';
  button.className = 'link';
  button.textContent = text;
  button.addEventListener('click', () => {
    if (!busy) changeSettings(app, { ...settingValues(app), [key]: table });
  });
  return button;
}

// what the detection found or the head unit has, next to each choice
function showSettingStates(app) {
  const suggestion = window.controlUnits.suggestions?.[app.id];
  const chosen = settingValues(app), onUnit = connected ? states.get(app.id) : undefined;
  for (const field of app.settingsFields) {
    const { text, tone, use } = settingState(field, { chosen: chosen[field.key], suggestion,
      saved: onUnit?.installed ? onUnit.dids?.[field.key] : undefined,
      unit: window.controlUnits.units?.find(({ ecu }) => ecu === field.key) });
    const cell = byId('settings-fields').querySelector('[data-key="' + field.key + '"] .setting-state');
    // drawing the same words again would take the keyboard off the button
    if (cell.textContent !== text) cell.replaceChildren(use ? useDetectedButton(app, field.key, use, text) : text);
    cell.dataset.tone = tone ?? '';
  }
}

// a table chosen by hand or left by an install gives way too: that of another control unit shows wrong values
document.addEventListener('control-units', () => {
  for (const [id, suggestion] of Object.entries(window.controlUnits.suggestions ?? {})) {
    const app = apps.find(entry => entry.id === id);
    if (!app?.settingsFields) continue;
    const { values, replaced, changed } = useDetected(chosenSettings(app), suggestion.settings, defaultSettings(app));
    suggestion.replaced = replaced;
    if (changed) editedSettings.set(id, values);
  }
  const app = apps.find(({ id }) => id === selected);
  if (app?.settingsFields) render();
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

// a release found on GitHub can move its app up; cards stay in place when nothing changes, so none loses the focus
function arrange() {
  const cards = [...document.querySelectorAll('.app-card')];
  const wanted = window.appOrder.inOrder(apps, releases.published).map(({ id }) => id);
  if (wanted.every((id, index) => id === apps[index].id)) return;
  apps.sort((a, b) => wanted.indexOf(a.id) - wanted.indexOf(b.id));
  for (const id of wanted) {
    const card = cards.find(({ dataset }) => dataset.id === id);
    card.parentNode.append(card);
  }
}

api.initialize().then(async settings => {
  consent = settings.consent;
  languages.fill(settings.languages);
  document.title = 'myNBT Apps Manager ' + settings.version;
  byId('version').textContent = 'v' + settings.version;
  connection.setDefault(settings.host);
  const last = window.lastLogin.read(localStorage);
  if (last) {
    connection.remember(last);
    byId('user').value = last.user;
  }
  connection.refreshAdapters();
  apps = window.appOrder.inOrder(settings.apps);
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
    card.addEventListener('click', () => {
      if (!picked) return select(app);
      if (!picked.delete(app.id)) picked.add(app.id);
      render();
    });
    (app.engine ? engineList(engineLabel(app)) : picker).append(card);
  }
  render();
  for (const app of apps.filter(entry => entry.releases)) refreshReleases(app);
  window.managerUpdate.start(settings.version, on => { busy = on; render(); }, render);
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
