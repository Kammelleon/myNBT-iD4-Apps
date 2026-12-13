// SPDX-License-Identifier: GPL-3.0-only
// the demo's settings, switched from its Demo menu, and the app states of its pretend head unit

const CHOICES = {
  start: ['On the head unit (applies on the next Connect)', [
    ['empty', 'Nothing installed'], ['all', 'Everything installed'],
    ['mixed', 'Mixed: installed, incomplete, not installed'], ['off', 'Turned off by the startup guard'],
    ['idle', 'Installed but not started'], ['unknown', 'Status unavailable']]],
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
  restart: ['Restart NBT', [['ok', 'The head unit restarts'], ['refused', 'The head unit refuses the restart']]],
  adapters: ['Network adapters', [
    ['one', 'One ENET adapter'], ['two', 'ENET and Wi-Fi'], ['none', 'Wi-Fi only, no ENET']]],
  speed: ['Speed', [['normal', 'Normal'], ['slow', 'Slow, to watch every step']]],
};

const settings = Object.fromEntries(Object.entries(CHOICES).map(([key, [, list]]) => [key, list[0][0]]));
const states = new Map();

function installed(id, flags = {}) {
  const state = { installed: true, flags: { armed: true, disabled: false, idle: false, ...flags } };
  return id === 'android-auto-and-carplay' ? { ...state, selected: 'a', running: 'a', version: '2026.12.13.1' } : state;
}

const STARTS = {
  empty: () => ({ installed: false, flags: {} }),
  all: id => installed(id),
  mixed: (id, index) => [installed(id), installed(id, { armed: false }), { installed: false, flags: {} }][index % 3],
  off: id => installed(id, { disabled: true }),
  idle: id => installed(id, { idle: true }),
  unknown: () => ({ error: 'Timeout: the head unit did not answer the status check.' }),
};

function resetHeadUnit(ids) {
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

module.exports = { CHOICES, settings, installed, resetHeadUnit, stateOf, setState, wait };
