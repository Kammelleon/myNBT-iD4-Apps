// SPDX-License-Identifier: GPL-3.0-only
// the two slots of the phone package: what they hold and which one the next install goes into
(function () {
  const byId = id => document.getElementById(id);
  const { plain } = window.releaseVersions;
  const choices = new Map();

  const free = state => (state?.slots ?? []).filter(({ inUse }) => !inUse);

  // without a choice the slot that is not in use, as the installer does on its own
  function target(app, state) {
    const open = free(state);
    return open.find(({ slot }) => slot === choices.get(app.id)) ??
      open.find(({ slot }) => slot === state.selected) ?? open[0];
  }

  function contentText({ state, version }) {
    if (state === 'empty') return 'Empty';
    const name = version ? plain(version) : 'Unknown version';
    return state === 'incomplete' ? name + ', incomplete' : name;
  }

  function useText({ slot, inUse, state }, selected) {
    if (inUse) return slot === selected ? 'In use now' : 'In use until the restart';
    return slot === selected && state !== 'empty' ? 'Used from the next restart' : '';
  }

  function line(text, name) {
    const element = document.createElement(name);
    element.textContent = text;
    return element;
  }

  function card(app, state, entry, { busy, choose }) {
    const label = document.createElement('label');
    label.className = 'slot';
    const input = document.createElement('input');
    input.type = 'radio';
    input.name = 'slot';
    input.value = entry.slot;
    input.disabled = busy || entry.inUse;
    input.checked = target(app, state) === entry;
    input.addEventListener('change', () => {
      choices.set(app.id, entry.slot);
      choose();
    });
    label.append(input, line('Slot ' + entry.slot.toUpperCase(), 'strong'), line(contentText(entry), 'span'),
      line(useText(entry, state.selected), 'small'));
    return label;
  }

  function show(app, state, options) {
    const box = byId('slots');
    box.hidden = !state?.slots;
    if (box.hidden) return;
    const focused = box.contains(document.activeElement);
    byId('slot-list').replaceChildren(...state.slots.map(entry => card(app, state, entry, options)));
    // the list was made again, so a choice by keyboard would lose its place
    if (focused) box.querySelector('input:checked')?.focus();
  }

  window.slots = {
    show,
    lines: state => (state?.slots ?? []).map(entry => 'Slot ' + entry.slot.toUpperCase() + ': ' + contentText(entry)),
    target: (app, state) => target(app, state)?.slot,
    // the chosen slot can still take that version
    takes: (app, state, version) => {
      const entry = state?.slots && target(app, state);
      return Boolean(entry && version) && (entry.state !== 'ready' || plain(entry.version) !== version);
    },
  };
})();
