// SPDX-License-Identifier: GPL-3.0-only
const api = window.installer;
const byId = id => document.getElementById(id);
const form = byId('connection');
const picker = byId('apps');
const actions = [...document.querySelectorAll('[data-operation]')];
const checks = [byId('understands'), byId('accepts-risk')];
const steps = [
  ['connect', 'Connect'], ['framework', 'Check head unit'], ['copy', 'Copy files'],
  ['guard', 'Arm startup guard'], ['restart', 'Restart head unit'],
];

const states = new Map();
let apps = [];
let selected;
let connected = false;
let consent = false;
let busy = false;
let progress;
let accepting = false;
let searching = false;

function appState() {
  return states.get(selected);
}

function updateState(descriptor, state) {
  const key = descriptor.payloadFolder ?? descriptor.id;
  for (const app of apps) {
    if ((app.payloadFolder ?? app.id) === key) states.set(app.id, state);
  }
}

function summary(state) {
  if (!connected) return 'Not connected';
  if (!state || state.error) return 'Status unavailable';
  if (state.flags?.disabled) return 'Turned off';
  if (!state.installed) return 'Not installed';
  // install writes armed last, so a folder without it is an install or uninstall that did not finish
  if (!state.flags?.armed) return 'Incomplete';
  return state.flags?.idle ? 'Not started' : 'Installed';
}

function render() {
  const descriptor = apps.find(({ id }) => id === selected);
  const state = appState();
  const installed = connected && state?.installed === true;
  for (const choice of picker.children) {
    choice.setAttribute('aria-pressed', String(choice.dataset.id === selected));
    const status = summary(states.get(choice.dataset.id));
    choice.querySelector('span').textContent = status;
    choice.querySelector('span').dataset.tone = status === 'Installed' ? 'good' :
      ['Turned off', 'Incomplete', 'Not started'].includes(status) ? 'bad' : '';
    choice.disabled = busy;
  }
  byId('connect').disabled = busy;
  // the session's head unit stays fixed until Disconnect, so the form cannot point at another one
  byId('search').disabled = (busy && !searching) || connected;
  byId('search').setAttribute('aria-busy', String(searching));
  byId('search').dataset.tip = searching ? 'Stop the search' : 'Search the ENET network (169.254.x.x) for the head unit';
  byId('connect').textContent = connected ? 'Disconnect' : 'Connect';
  byId('connect').classList.toggle('primary', !connected);
  for (const input of form.querySelectorAll('input, select')) input.disabled = busy || connected;
  byId('app').hidden = !descriptor;
  byId('intro').hidden = Boolean(descriptor);
  if (!descriptor) return;

  const badge = byId('install-state');
  const slot = byId('slot-status');
  slot.hidden = !connected || !state?.installed || !state.selected;
  slot.textContent = slot.hidden ? '' : 'Selected slot ' + state.selected.toUpperCase() +
    ', running slot ' + (state.running?.toUpperCase() ?? 'none') + (state.version ? ', version ' + state.version : '');
  badge.hidden = !connected;
  badge.textContent = summary(state);
  const shown = summary(state);
  badge.dataset.tone = shown === 'Installed' ? 'good' :
    ['Turned off', 'Incomplete', 'Not started', 'Status unavailable'].includes(shown) ? 'bad' : '';
  byId('consent').hidden = consent || !connected;
  for (const action of actions) {
    const operation = action.dataset.operation;
    action.disabled = busy || !connected || (['install', 'uninstall'].includes(operation) && !consent);
  }
  // Install while the app is not there, Update and Uninstall once it is
  if (installed) byId('install').disabled = true;
  else byId('update').disabled = byId('uninstall').disabled = true;
}

function connectionState(state, label) {
  const element = byId('connection-state');
  element.dataset.state = state;
  element.textContent = label;
}

function fill(element, text, tone) {
  const { title, advice } = tone === 'error' ? explainError(text) : { title: text, advice: '' };
  element.querySelector('strong').textContent = title;
  element.querySelector('span').textContent = advice;
  element.dataset.tone = tone;
  element.hidden = !text;
}

function message(text = '', tone = '') {
  fill(byId('message'), text, tone);
  byId('show-log').hidden = tone !== 'error';
}

function notice(text = '') {
  fill(byId('connection-notice'), text, 'error');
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
  byId('package-note').textContent = app.packageNote ?? '';
  byId('package-note').hidden = !app.packageNote;
  byId('app-image').src = app.image;
  byId('app-image').alt = app.packageNote ? '' : app.name + ' in iDrive';
  byId('progress').hidden = true;
  message(states.get(selected)?.error, 'error');
  render();
}

function showProgress({ step, copied }) {
  progress = step;
  const total = Math.max(apps.find(({ id }) => id === selected).fileCount, copied ?? 0);
  const active = steps.findIndex(([id]) => id === step);
  byId('steps').replaceChildren(...steps.map(([id, label], index) => {
    const item = document.createElement('li');
    item.textContent = id === 'copy' ? label + ' (' + (copied ?? (index < active ? total : 0)) + '/' + total + ')' : label;
    if (index < active) item.className = 'complete';
    if (index === active) item.setAttribute('aria-current', 'step');
    return item;
  }));
  byId('progress-bar').value = [8, 20, 35 + (copied ?? 0) * 43 / (total || 1), 90, 100][active];
  byId('progress').hidden = false;
}

function appendLog(text) {
  const log = byId('log');
  log.append(document.createTextNode(text + '\n'));
  log.scrollTop = log.scrollHeight;
}

async function operate(operation) {
  if (busy) return;
  busy = true;
  progress = null;
  message();
  byId('progress').hidden = true;
  render();
  const descriptor = apps.find(({ id }) => id === selected);
  try {
    const result = await api.operate({ id: selected, operation });
    if (operation === 'install') {
      updateState(descriptor, result ?? { installed: true, flags: { armed: true } });
      const note = descriptor.packageNote ? 'Restart iDrive, then hold BACK to open CarPlay or Android Auto.' :
        'Restart the head unit to load the page.';
      message('Installed. ' + (descriptor.restartNote ?? note), 'good');
    } else if (operation === 'uninstall') {
      updateState(descriptor, result ?? { installed: false, flags: {} });
      message('Uninstalled.' + (descriptor.restartNote ? ' ' + descriptor.restartNote : ''), 'good');
    } else if (operation === 'status') {
      updateState(descriptor, result);
      message('Status refreshed.', 'good');
    } else if (operation === 'logs' && !result?.canceled) {
      message('Logs saved.', 'good');
    }
  } catch (error) {
    if ((operation === 'install' && ['copy', 'guard'].includes(progress)) || ['uninstall', 'status'].includes(operation)) {
      updateState(descriptor, { error: error.message });
    }
    byId('progress').hidden = true;
    message(error.message, 'error');
  } finally {
    busy = false;
    render();
  }
}

form.addEventListener('submit', async event => {
  event.preventDefault();
  if (busy) return;
  if (connected) {
    busy = true;
    render();
    try {
      await api.disconnect();
    } catch (error) {
      appendLog('Error: ' + error.message);
    } finally {
      busy = false;
      connected = false;
      states.clear();
      byId('progress').hidden = true;
      message();
      connectionState('offline', 'Not connected');
      render();
    }
    return;
  }
  const data = Object.fromEntries(new FormData(form));
  form.elements.password.value = '';
  data.port = Number(data.port);
  busy = true;
  connected = false;
  byId('progress').hidden = true;
  message();
  notice();
  connectionState('working', 'Connecting…');
  render();
  try {
    const result = await api.connect(data);
    states.clear();
    for (const [id, state] of Object.entries(result)) states.set(id, state);
    connected = true;
    connectionState('connected', 'Connected');
    if (appState()?.error) message(appState().error, 'error');
  } catch (error) {
    states.clear();
    connectionState('offline', 'Not connected');
    notice(error.message);
  } finally {
    data.password = '';
    busy = false;
    render();
  }
});

// the adapter list is read again whenever it is opened, since Windows gives a newly plugged ENET port its 169.254
// address only after a while; a chosen adapter stays chosen as long as it still exists
async function loadAdapters() {
  const choice = byId('adapter');
  const current = choice.value;
  let adapters;
  try {
    adapters = await api.adapters();
  } catch {
    return;
  }
  const linked = adapters.filter(adapter => adapter.linkLocal);
  const automatic = new Option(linked.length === 1 ? 'Automatic (' + linked[0].name + ')' : 'Automatic', '');
  choice.replaceChildren(automatic, ...adapters.map(adapter => new Option(
    adapter.name + ' · ' + adapter.address + (adapter.linkLocal ? '' : ' (no ENET address)'), adapter.address)));
  choice.value = adapters.some(adapter => adapter.address === current) ? current : '';
}

byId('adapter').addEventListener('pointerdown', loadAdapters);
byId('adapter').addEventListener('focus', loadAdapters);

byId('search').addEventListener('click', async () => {
  if (searching) {
    api.cancelSearch();
    return;
  }
  if (busy) return;
  busy = true;
  searching = true;
  notice();
  connectionState('working', 'Searching for the head unit…');
  render();
  try {
    const found = await api.search({ localAddress: byId('adapter').value });
    if (found) {
      byId('host').value = found.host;
      byId('port').value = found.port;
      await loadAdapters();
      if (found.localAddress) byId('adapter').value = found.localAddress;
      connectionState('found', 'Found at ' + found.host + ':' + found.port);
    } else {
      connectionState('offline', 'Not connected');
      notice('No head unit found');
    }
  } catch (error) {
    connectionState('offline', 'Not connected');
    notice(error.message);
  } finally {
    busy = false;
    searching = false;
    render();
    if (byId('connection-state').dataset.state === 'found') form.elements.password.focus();
  }
});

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

byId('show-log').addEventListener('click', () => {
  byId('log-panel').open = true;
  byId('log-panel').scrollIntoView({ behavior: 'smooth', block: 'end' });
});

api.onSearchProgress(({ checked, total }) => {
  if (searching) connectionState('working', 'Searching… ' + Math.floor(checked * 100 / total) + '%');
});

for (const check of checks) check.addEventListener('change', async () => {
  if (accepting || !checks.every(input => input.checked)) return;
  accepting = true;
  try {
    await api.consent({ understands: true, acceptsRisk: true });
    const moveFocus = checks.includes(document.activeElement);
    consent = true;
    render();
    if (moveFocus) (actions[0].disabled ? byId('connect') : actions[0]).focus();
  } catch (error) {
    checks[1].checked = false;
    message(error.message, 'error');
  } finally {
    accepting = false;
  }
});

for (const action of actions) action.addEventListener('click', () => operate(action.dataset.operation));

api.onProgress(showProgress);
api.onLog(appendLog);
api.onDisconnect(() => {
  connected = false;
  states.clear();
  connectionState('offline', 'Not connected');
  render();
});

api.initialize().then(settings => {
  consent = settings.consent;
  document.title = 'NBT iD4 Apps Manager ' + settings.version;
  byId('host').value = settings.host;
  loadAdapters();
  apps = settings.apps;
  for (const app of apps) {
    const item = document.createElement('button');
    item.type = 'button';
    item.className = 'app-choice';
    item.dataset.id = app.id;
    item.append(document.createTextNode(app.name), document.createElement('span'));
    item.addEventListener('click', () => select(app));
    picker.append(item);

    const card = document.createElement('button');
    card.type = 'button';
    card.className = 'app-card';
    const image = document.createElement('img');
    image.src = app.image;
    image.alt = '';
    const name = document.createElement('strong');
    name.textContent = app.name;
    const about = document.createElement('span');
    about.textContent = app.description;
    card.append(image, name, about);
    card.addEventListener('click', () => select(app));
    byId('featured').append(card);
  }
  render();
}).catch(error => {
  appendLog('Error: ' + error.message);
  byId('log-panel').open = true;
});
