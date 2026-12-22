// SPDX-License-Identifier: GPL-3.0-only
// the looks an app comes in: a card with a picture for each, and the big preview of the one that gets installed
(function () {
  const byId = id => document.getElementById(id);
  // a choice stays until that style is on the head unit, also through Connect
  const choices = new Map();
  // what the head unit had when it last told, for a repair after an operation that failed
  const seen = new Map();

  const known = (app, id) => app.styles?.find(style => style.id === id);

  // versions from before there was a choice had the first style and left no word about it
  function left(app, state) {
    if (!app.styles || !state?.installed) return undefined;
    return known(app, state.style) ?? app.styles[0];
  }

  // an install that was cut short may have files of two styles
  const onUnit = (app, state) => state?.flags?.armed ? left(app, state) : undefined;

  // the user's choice, else the style on the head unit, else the default
  function chosen(app, state) {
    return app.styles && (known(app, choices.get(app.id)) ?? left(app, state) ?? seen.get(app.id) ?? app.styles[0]);
  }

  function differs(app, state) {
    const now = onUnit(app, state);
    return Boolean(now) && chosen(app, state) !== now;
  }

  function card(app, style, choose) {
    const label = document.createElement('label');
    label.className = 'style-card';
    const input = document.createElement('input');
    input.type = 'radio';
    input.name = 'style';
    input.value = style.id;
    input.addEventListener('change', () => {
      choices.set(app.id, style.id);
      choose();
    });
    const picture = document.createElement('img');
    picture.src = style.image;
    picture.alt = '';
    const name = document.createElement('strong');
    name.textContent = style.name;
    const chip = document.createElement('em');
    chip.className = 'badge';
    chip.dataset.tone = 'good';
    chip.textContent = 'On the NBT';
    label.append(input, picture, name, chip);
    return label;
  }

  function preview(app, style) {
    const image = byId('app-image');
    const source = style?.image ?? app.image;
    if (image.src !== source) image.src = source;
    image.alt = app.payloadFolder === 'phone' ? '' : app.name + ' in iDrive' + (style ? ', style ' + style.name : '');
  }

  let shown;
  function show(app, state, { busy, choose }) {
    const now = onUnit(app, state);
    if (left(app, state)) seen.set(app.id, left(app, state));
    else if (state && !state.error) seen.delete(app.id);
    const style = chosen(app, state);
    preview(app, style);
    const box = byId('styles');
    box.hidden = !style;
    if (!style) return;
    // the cards are made once per app, so a choice by keyboard keeps its place
    if (shown !== app.id) byId('style-list').replaceChildren(...app.styles.map(entry => card(app, entry, choose)));
    shown = app.id;
    for (const label of byId('style-list').children) {
      const input = label.querySelector('input');
      input.checked = input.value === style.id;
      input.disabled = busy;
      label.querySelector('.badge').hidden = input.value !== now?.id;
    }
    byId('style-note').textContent = differs(app, state) ?
      'The NBT has ' + now.name + '. Press Change style to install ' + style.name + ' in its place.' :
      'The preview shows the style that gets installed. To change it later, install the app again.';
  }

  window.styles = {
    show,
    differs,
    chosen: (app, state) => chosen(app, state)?.id,
    installed: app => choices.delete(app.id),
  };
})();
