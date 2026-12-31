// SPDX-License-Identifier: GPL-3.0-only
// the Detect control units button and its list in the sidebar
(function () {
  const button = document.getElementById('detect');
  const drawer = document.getElementById('units-drawer');
  const list = document.getElementById('units');
  const view = { generation: 0, units: null, suggestions: null };
  const changed = () => document.dispatchEvent(new CustomEvent('control-units'));

  function line(unit) {
    if (unit.status === 'none') return [unit.unit, 'no answer'];
    if (unit.status === 'manual') return [unit.unit, 'manual'];
    if (unit.status === 'refused') return [unit.unit, 'refused the read'];
    if (unit.status === 'skipped') return [unit.unit, 'not read'];
    if (unit.status === 'unknown') return [unit.unit, 'unlisted index ' + unit.index];
    return [unit.unit, unit.name + (unit.engine ? ' · ' + unit.engine : '')];
  }

  function show(units, error) {
    list.replaceChildren();
    for (const unit of units ?? []) {
      const [name, value] = line(unit);
      const item = document.createElement('li');
      item.dataset.status = unit.status;
      const label = document.createElement('span');
      label.textContent = name;
      const text = document.createElement('strong');
      text.textContent = value;
      if (unit.index) text.title = 'SGBD index ' + unit.index + (unit.table ? ', table ' + unit.table : '');
      item.append(label, text);
      list.append(item);
    }
    if (error) {
      const item = document.createElement('li');
      item.dataset.status = 'error';
      item.textContent = error;
      list.append(item);
    }
    drawer.hidden = !list.children.length;
  }

  // a result from before a disconnect or a newer run is dropped
  view.clear = () => {
    view.generation += 1;
    if (!view.units && !view.suggestions && drawer.hidden) return;
    view.units = view.suggestions = null;
    show(null);
    changed();
  };

  // the window's shared busy state guards this run, so nothing else talks to the head unit meanwhile
  view.run = async () => {
    view.clear();
    const generation = view.generation;
    drawer.open = true;
    button.setAttribute('aria-busy', 'true');
    try {
      const result = await window.installer.identify();
      if (generation !== view.generation) return;
      ({ units: view.units, suggestions: view.suggestions } = result);
      show(view.units, result.stopped);
      changed();
    } catch (error) {
      if (generation === view.generation) show(null, error.message.replace(/^Error invoking remote method '[^']+': (Error: )?/, ''));
    } finally {
      button.removeAttribute('aria-busy');
    }
  };

  window.controlUnits = view;
})();
