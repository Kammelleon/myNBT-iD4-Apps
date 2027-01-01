// SPDX-License-Identifier: GPL-3.0-only
// the demo's settings, switched from its Demo menu, and the app states of its pretend head unit

const CHOICES = {
  start: ['On the head unit (applies on the next Connect)', [
    ['empty', 'Nothing installed'], ['all', 'Everything installed'],
    ['mixed', 'Mixed: installed, incomplete, not installed'], ['off', 'Turned off by the startup guard'],
    ['idle', 'Installed but not started'], ['older', 'An older CarPlay and Android Auto package without slots'],
    ['unknown', 'Status unavailable']]],
  search: ['Search', [
    ['found', 'Finds 169.254.199.99, port 22'], ['found31', 'Finds 169.254.12.34, port 31'],
    ['none', 'Finds no head unit'], ['nolink', 'No ENET link']]],
  connect: ['Connect', [
    ['ok', 'Connects'], ['password', 'Wrong password'], ['unreachable', 'Head unit not reachable'],
    ['drops', 'Connection drops after 15 s']]],
  operation: ['Install and uninstall', [
    ['ok', 'Succeed'], ['lost', 'Connection lost while copying'], ['unsupported', 'Head unit not supported'],
    ['mismatch', 'A file does not copy correctly']]],
  update: ['Check for updates', [
    ['current', 'The head unit has the latest version'], ['older', 'The head unit has an older version']]],
  identify: ['Detect control units', [
    ['n55', 'N55 with MEVD17.2, 8HP and xDrive'], ['manual', 'The same with a manual gearbox'],
    ['unknown', 'An engine index not in the table'], ['busy', 'A gauge page holds the tunnel']]],
  phone: ['Android Auto and CarPlay version (applies on the next Connect)', [
    ['older', 'An older release'], ['current', 'The newest release']]],
  internet: ['Internet', [
    ['ok', 'GitHub answers'], ['offline', 'No internet'], ['damaged', 'A download arrives damaged']]],
  manager: ['New Apps Manager (applies on Start over)', [
    ['offered', 'A newer version is out'], ['refused', 'The new version does not start'],
    ['updated', 'It was just updated'], ['none', 'This is the newest version']]],
  restart: ['Restart NBT', [['ok', 'The head unit restarts'], ['refused', 'The head unit refuses the restart']]],
  adapters: ['Network adapters', [
    ['one', 'One ENET adapter'], ['two', 'ENET and Wi-Fi'], ['none', 'Wi-Fi only, no ENET'],
    ['moved', 'The ENET adapter gets another address'], ['unreadable', 'The adapter list cannot be read']]],
  ssh: ['SSH over ENET (connection screen)', [
    ['closed', 'Locked - Open SSH, connect, then Close SSH'],
    ['opened', 'Unlocked by this Manager - connect, then Close SSH'],
    ['unlocked', 'Unlocked some other way - no record, offers a forced Close SSH'],
    ['force-close-fails', 'Unlocked some other way, but the forced Close SSH cannot be confirmed'],
    ['already-open', 'Locked, but Open SSH finds it already open'], ['open-fails', 'Open SSH fails after it began'],
    ['close-fails', 'Unlocked, but Close SSH cannot be confirmed'], ['unclear', 'Port 22 does not answer'],
    ['no-gateway', 'No ENET answer - the search falls back to the scan'],
    ['ambiguous', 'Two ENET gateways answer']]],
  wifi: ['Car Wi-Fi', [['on', 'On, with SSH on port 8000'], ['no-ssh', 'On, without SSH on port 8000'], ['off', 'Off now'],
    ['none', 'Never made']]],
  speed: ['Speed', [['normal', 'Normal'], ['slow', 'Slow, to watch every step']]],
};

const RELEASES = ['2026.12.14.48-be19f03d', '2026.12.12.45-0a1b2c3d', '2026.12.10.41-4e5f6a7b'].map((version, index) => ({
  version, published: `2026-12-${14 - index * 2}T12:00:00Z`, size: 2500000,
  notes: `Demo notes of ${version}.\n\n- a change\n- another change`,
}));

const PHONE = 'android-auto-and-carplay';
const settings = Object.fromEntries(Object.entries(CHOICES).map(([key, [, list]]) => [key, list[0][0]]));
const states = new Map();

function installed(id, flags = {}, version = settings.phone === 'older' ? RELEASES[1].version : RELEASES[0].version) {
  const state = { installed: true, flags: { armed: true, disabled: false, idle: false, ...flags } };
  return id === PHONE ? intoSlot(state, 'a', version, { slots: [{ slot: 'b', state: 'ready', version: RELEASES[2].version }] }) :
    state;
}

// the phone package's state with that version in the slot; the other slot and the one in use stay as they were
function intoSlot(state, selected, version, { running = 'a', slots = [] } = {}) {
  const name = version.replace(/\+CLEAN$/, '') + '+CLEAN';
  const content = ['a', 'b'].map(slot => ({ state: 'empty', version: null, ...slots.find(entry => entry.slot === slot),
    ...(slot === selected ? { state: 'ready', version: name } : {}), slot, active: slot === running, inUse: slot === running }))
    .map(entry => ({ ...entry, starts: entry.state === 'ready' }));
  return { ...state, selected, running, version: name, slots: content };
}

function startFrom(state, selected) {
  return { ...state, selected, version: state.slots.find(({ slot }) => slot === selected).version };
}

function withoutSlot(state, slot) {
  const slots = state.slots.map(entry => entry.slot === slot ? { ...entry, state: 'empty', starts: false, version: null } : entry);
  const kept = slots.find(entry => entry.slot !== slot);
  return { ...state, slots, selected: kept.slot, version: kept.version };
}

// the restart starts the selected slot
function restarted() {
  const state = states.get(PHONE);
  if (!state?.slots || !state.installed) return;
  const slots = state.slots.map(entry => ({ ...entry, active: entry.slot === state.selected, inUse: entry.slot === state.selected }));
  states.set(PHONE, { ...state, running: state.selected, slots });
}

const EMPTY = { selected: 'a', running: null, version: null,
  slots: ['a', 'b'].map(slot => ({ slot, active: false, inUse: false, state: 'empty', starts: false, version: null })) };

const STARTS = {
  empty: id => ({ installed: false, flags: {}, ...(id === PHONE ? EMPTY : {}) }),
  all: id => installed(id),
  mixed: (id, index) => [installed(id), installed(id, { armed: false }), { installed: false, flags: {} }][index % 3],
  off: id => installed(id, { disabled: true }),
  idle: id => installed(id, { idle: true }),
  older: id => id === 'android-auto-and-carplay' ? { installed: true, selected: 'a', running: null,
    version: '2026.12.05.2', flags: { armed: false, disabled: false, idle: false, older: true } } :
    { installed: false, flags: {} },
  unknown: () => ({ error: 'Timeout: the head unit did not answer the status check.' }),
};

const chosen = new Set();

function resetHeadUnit(ids) {
  chosen.clear();
  ids.forEach((id, index) => states.set(id, STARTS[settings.start](id, index)));
}

function stateOf(id) {
  return states.get(id);
}

function setState(id, state) {
  states.set(id, state);
  return state;
}

const wait = ms => new Promise(resolve => setTimeout(resolve, settings.speed === 'slow' ? ms * 4 : ms));

const carWifi = async () => settings.wifi === 'none' ? null : { name: 'BMW 12345', password: 'demo2345abcdefgh',
  on: settings.wifi !== 'off', ssh: settings.wifi !== 'no-ssh', address: '192.168.105.1', port: 8000 };

// the options for all pages, saved on the pretend head unit
const options = {
  read: async (_session, id) => chosen.has(id),
  async set(_session, id, on) {
    await wait(400);
    if (on) chosen.add(id);
    else chosen.delete(id);
    return on;
  },
};

module.exports = { CHOICES, RELEASES, settings, installed, intoSlot, startFrom, withoutSlot, restarted, resetHeadUnit,
  stateOf, setState, wait, options, carWifi };
