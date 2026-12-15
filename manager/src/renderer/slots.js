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

  // the active slot is confirmed by its own plugin, or by the restart
  const failed = ({ active, state, starts }) => state === 'ready' && !active && !starts;

  function useText(state, entry) {
    if (failed(entry)) return 'Failed to start';
    if (entry.inUse) return entry.slot === state.selected ? '' : 'In use until the restart';
    // nothing is promised for a package that is turned off
    const { armed, disabled } = state.flags ?? {};
    return entry.slot === state.selected && entry.state === 'ready' && armed && !disabled ? 'Starts after the restart' : '';
  }

  // a slot that is not in use can be emptied as long as the other one can take over
  const canRemove = (state, { slot, inUse, state: content }) => !inUse && content !== 'empty' &&
    state.slots.some(other => other.slot !== slot && other.state === 'ready' && !failed(other));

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
    const title = line('Slot ' + entry.slot.toUpperCase(), 'strong');
    if (entry.active) {
      const chip = line('Active', 'em');
      chip.className = 'badge';
      chip.dataset.tone = 'good';
      title.append(chip);
    }
    const use = line(useText(state, entry), 'small');
    use.classList.toggle('next', !entry.inUse && !failed(entry));
    label.append(input, title, line(contentText(entry), 'span'), use);
    const name = 'slot ' + entry.slot.toUpperCase();
    const links = document.createElement('div');
    if (start && entry.state === 'ready' && entry.slot !== state.selected && !failed(entry) && !state.flags?.disabled) {
      links.append(action('Start from this slot', 'Start from ' + name, busy, () => start(entry.slot)));
    }
    if (remove && canRemove(state, entry)) {
      links.append(action('Uninstall', 'Uninstall the version in ' + name, busy, () => remove(entry.slot)));
    }
    if (links.childElementCount) label.append(links);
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
    text: contentText,
    removable: state => (state?.slots ?? []).some(entry => canRemove(state, entry)),
    lines: state => (state?.slots ?? []).map(entry => 'Slot ' + entry.slot.toUpperCase() + ': ' + contentText(entry)),
    // the version an install of that one would delete although nothing else keeps it, with the slot it is in
    lost: (app, state, version) => {
      const entry = state?.slots && target(app, state);
      const other = entry && state.slots.find(({ slot }) => slot !== entry.slot);
      return entry?.state === 'ready' && !failed(entry) && plain(entry.version) !== version &&
        other.state === 'ready' && plain(other.version) === version ? entry : null;
    },
    target: (app, state) => target(app, state)?.slot,
    // the chosen slot can still take that version
    takes: (app, state, version, repair) => {
      const entry = state?.slots && target(app, state);
      return Boolean(entry && version) && (repair || entry.state !== 'ready' || failed(entry) || plain(entry.version) !== version);
    },
  };
})();
