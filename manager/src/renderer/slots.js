// SPDX-License-Identifier: GPL-3.0-only
// the two slots of the phone package: what they hold, where the next install goes, which one starts next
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
    return slot === selected && state === 'ready' ? 'Starts after the restart' : '';
  }

  // a slot that is not in use can be emptied as long as the other one can take over
  const canRemove = (state, { slot, inUse, state: content }) => !inUse && content !== 'empty' &&
    state.slots.some(other => other.slot !== slot && other.state === 'ready');

  // nothing is promised for a package that is turned off or that the head unit refused to start
  function startText(state) {
    const next = state?.slots?.find(({ slot }) => slot === state.selected);
    const { armed, disabled, rejected } = state?.flags ?? {};
    return next?.state === 'ready' && armed && !disabled && !rejected ?
      'After a restart the NBT starts ' + contentText(next) + ' from slot ' + next.slot.toUpperCase() + '.' : '';
  }

  function action(text, label, busy, run) {
    const button = line(text, 'button');
    button.type = 'button';
    button.className = 'link';
    button.disabled = busy;
    button.setAttribute('aria-label', label);
    button.addEventListener('click', run);
    return button;
  }

  function line(text, name) {
    const element = document.createElement(name);
    element.textContent = text;
    return element;
  }

  function card(app, state, entry, { busy, choose, start, remove }) {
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
    const name = 'slot ' + entry.slot.toUpperCase();
    const links = document.createElement('div');
    if (start && entry.state === 'ready' && entry.slot !== state.selected) {
      links.append(action('Start from this slot', 'Start from ' + name, busy, () => start(entry.slot)));
    }
    if (remove && canRemove(state, entry)) {
      links.append(action('Remove', 'Remove the version in ' + name, busy, () => remove(entry.slot)));
    }
    if (links.childElementCount) label.append(links);
    return label;
  }

  function show(app, state, options) {
    const box = byId('slots');
    box.hidden = !state?.slots;
    if (box.hidden) return;
    byId('slot-start').textContent = startText(state);
    const focused = box.contains(document.activeElement);
    byId('slot-list').replaceChildren(...state.slots.map(entry => card(app, state, entry, options)));
    // the list was made again, so a choice by keyboard would lose its place
    if (focused) box.querySelector('input:checked')?.focus();
  }

  window.slots = {
    show,
    text: contentText,
    startText,
    removable: state => (state?.slots ?? []).some(entry => canRemove(state, entry)),
    lines: state => (state?.slots ?? []).map(entry => 'Slot ' + entry.slot.toUpperCase() + ': ' + contentText(entry)),
    target: (app, state) => target(app, state)?.slot,
    // the chosen slot can still take that version
    takes: (app, state, version) => {
      const entry = state?.slots && target(app, state);
      return Boolean(entry && version) && (entry.state !== 'ready' || plain(entry.version) !== version);
    },
  };
})();
