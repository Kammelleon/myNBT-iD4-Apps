// SPDX-License-Identifier: GPL-3.0-only
const api = window.installer;
const byId = id => document.getElementById(id);
const form = byId('connection');
const picker = byId('plugins');
const actions = [...document.querySelectorAll('[data-operation]')];
const speedInputs = [...document.querySelectorAll('input[name="speed"]')];
const readerDialog = byId('reader-dialog');
const readerDuration = byId('reader-duration');
const checks = [byId('understands'), byId('accepts-risk')];
const steps = [
  ['connect', 'Connect'], ['framework', 'Check head unit'], ['copy', 'Copy files'],
  ['guard', 'Arm startup guard'], ['restart', 'Restart head unit'],
];

const states = new Map();
let plugins = [];
let selected;
let connected = false;
let consent = false;
let busy = false;
let progress;
let accepting = false;
let searching = false;

function pluginState() {
  return states.get(selected);
}

function summary(state) {
  if (!connected) return 'Not connected';
  if (!state || state.error) return 'Status unavailable';
  if (state.flags?.disabled) return 'Turned off';
  return state.installed ? 'Installed' : 'Not installed';
}

function guardText(state) {
  if (!state?.installed) return '—';
  if (state.flags?.disabled) return 'Turned the page off after an early restart. Install again to retry.';
  if (state.proven && !state.flags?.attempt) return 'Passed: the page survived its first start';
  if (state.flags?.armed) return 'Armed: the next start is checked for two minutes';
  return '—';
}

function render() {
  const descriptor = plugins.find(({ id }) => id === selected);
  const state = pluginState();
  const installed = connected && state?.installed === true;
  for (const choice of picker.children) {
    choice.setAttribute('aria-pressed', String(choice.dataset.id === selected));
    const status = summary(states.get(choice.dataset.id));
    choice.querySelector('span').textContent = status;
    choice.querySelector('span').dataset.tone = status === 'Installed' ? 'good' : status === 'Turned off' ? 'bad' : '';
    choice.disabled = busy;
  }
  byId('connect').disabled = busy;
  byId('search').disabled = busy && !searching;
  byId('search').setAttribute('aria-busy', String(searching));
  byId('search').dataset.tip = searching ? 'Stop the search' : 'Search the ENET network (169.254.x.x) for the head unit';
  byId('connect').textContent = connected ? 'Disconnect' : 'Connect';
  byId('connect').classList.toggle('primary', !connected);
  for (const input of form.querySelectorAll('input, select')) input.disabled = busy;
  byId('plugin').hidden = !descriptor;
  byId('intro').hidden = Boolean(descriptor);
  if (!descriptor) return;

  const badge = byId('install-state');
  badge.hidden = !connected;
  badge.textContent = summary(state);
  badge.dataset.tone = state?.flags?.disabled || state?.error ? 'bad' : installed ? 'good' : '';
  byId('consent').hidden = consent || !connected;
  byId('settings').hidden = !installed;
  for (const action of actions) {
    const operation = action.dataset.operation;
    if (operation === 'boost-run') action.hidden = !descriptor.readerDurations?.length;
    action.disabled = busy || !connected || (['install', 'uninstall'].includes(operation) && !consent);
  }
  // Install while the app is not there, Update and Uninstall once it is
  if (installed) byId('install').disabled = true;
  else byId('update').disabled = byId('uninstall').disabled = true;
  byId('refresh').disabled = busy || !installed;
  for (const speed of speedInputs) speed.checked = Number(speed.value) === (state?.speed ?? 2);
  byId('guard-state').textContent = connected ? guardText(state) : '—';
  const framework = state?.framework;
  byId('framework-state').textContent = framework === 'Passed' ? 'Passed: the head unit has everything the page needs' :
    framework === 'Failed' ? 'Failed: see the log' : 'Not run yet';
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

function select(plugin) {
  byId('progress').hidden = true;
  if (selected === plugin.id) {
    selected = undefined;
    message();
    render();
    return;
  }
  selected = plugin.id;
  byId('plugin-name').textContent = plugin.name;
  byId('plugin-description').textContent = plugin.description;
  byId('plugin-image').src = plugin.image;
  byId('plugin-image').alt = plugin.name + ' in iDrive';
  readerDuration.replaceChildren(...(plugin.readerDurations ?? []).map(seconds =>
    new Option(seconds + ' seconds', seconds, seconds === 120, seconds === 120)));
  byId('progress').hidden = true;
  message(states.get(selected)?.error, 'error');
  render();
}

function showProgress({ step, copied }) {
  progress = step;
  const total = plugins.find(({ id }) => id === selected).fileCount;
  const active = steps.findIndex(([id]) => id === step);
  byId('steps').replaceChildren(...steps.map(([id, label], index) => {
    const item = document.createElement('li');
    item.textContent = id === 'copy' ? label + ' (' + (copied ?? (index < active ? total : 0)) + '/' + total + ')' : label;
    if (index < active) item.className = 'complete';
    if (index === active) item.setAttribute('aria-current', 'step');
    return item;
  }));
  byId('progress-bar').value = [8, 20, 35 + (copied ?? 0) * 43 / total, 90, 100][active];
  byId('progress').hidden = false;
}

function appendLog(text) {
  const log = byId('log');
  log.append(document.createTextNode(text + '\n'));
  log.scrollTop = log.scrollHeight;
}

async function operate(operation, { level, seconds } = {}) {
  if (busy) return;
  busy = true;
  progress = null;
  message();
  byId('progress').hidden = true;
  render();
  try {
    const result = await api.operate({ id: selected, operation, level, seconds });
    const state = pluginState() ?? {};
    if (operation === 'install') {
      states.set(selected, { installed: true, flags: { armed: true }, speed: state.speed ?? 2, framework: 'Passed' });
      message('Installed. Restart the head unit to load the page.', 'good');
    } else if (operation === 'uninstall') {
      states.set(selected, { installed: false, flags: {}, speed: 2, framework: state.framework });
      message('Uninstalled.', 'good');
    } else if (operation === 'check') {
      states.set(selected, { ...state, framework: 'Passed' });
      message('The head unit has everything the page needs.', 'good');
    } else if (operation === 'status') {
      states.set(selected, { ...result, framework: state.framework });
      byId('log-panel').open = true;
    } else if (operation === 'speed') {
      states.set(selected, { ...state, speed: result });
    } else if (!result?.canceled) {
      message(operation === 'logs' ? 'Logs saved.' : 'Boost reader finished (exit code ' + result + ').',
        operation === 'logs' || result === 0 ? 'good' : 'error');
    }
  } catch (error) {
    if (operation === 'check' || (operation === 'install' && progress === 'framework')) {
      states.set(selected, { ...pluginState(), framework: 'Failed' });
    } else if (operation === 'install' && ['copy', 'guard'].includes(progress)) {
      states.set(selected, { error: error.message, framework: 'Passed' });
    } else if (operation === 'uninstall' || operation === 'status') {
      states.set(selected, { error: error.message, framework: pluginState()?.framework });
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
    if (pluginState()?.error) message(pluginState().error, 'error');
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
  const plugin = plugins.find(({ id }) => id === selected);
  if (plugin && !busy) select(plugin);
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

for (const action of actions) action.addEventListener('click', () => {
  if (action.dataset.operation === 'boost-run') {
    readerDialog.returnValue = '';
    readerDialog.showModal();
  } else operate(action.dataset.operation);
});
readerDialog.addEventListener('close', () => {
  if (readerDialog.returnValue === 'run') operate('boost-run', { seconds: Number(readerDuration.value) });
});
for (const speed of speedInputs) speed.addEventListener('change', () => operate('speed', { level: Number(speed.value) }));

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
  byId('version').textContent = 'Version ' + settings.version;
  byId('host').value = settings.host;
  loadAdapters();
  plugins = settings.plugins;
  for (const plugin of plugins) {
    const item = document.createElement('button');
    item.type = 'button';
    item.className = 'plugin-choice';
    item.dataset.id = plugin.id;
    item.append(document.createTextNode(plugin.name), document.createElement('span'));
    item.addEventListener('click', () => select(plugin));
    picker.append(item);

    const card = document.createElement('button');
    card.type = 'button';
    card.className = 'card-plugin';
    const image = document.createElement('img');
    image.src = plugin.image;
    image.alt = '';
    const name = document.createElement('strong');
    name.textContent = plugin.name;
    const about = document.createElement('span');
    about.textContent = plugin.description;
    card.append(image, name, about);
    card.addEventListener('click', () => select(plugin));
    byId('featured').append(card);
  }
  render();
}).catch(error => {
  appendLog('Error: ' + error.message);
  byId('log-panel').open = true;
});
