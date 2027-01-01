// SPDX-License-Identifier: GPL-3.0-only
// light, dark or as the system: sets the theme before the page is drawn and keeps the choice
(function (root) {
  const KEY = 'appearance';
  const CHOICES = ['auto', 'light', 'dark'];

  // a page can name another first choice in its data-appearance
  // the event "appearance" tells the page that data-theme has changed
  function start({ document, storage, system }) {
    const saved = storage.getItem(KEY);
    const first = document.documentElement.dataset.appearance ?? 'light';
    let choice = CHOICES.includes(saved) ? saved : first;

    function show() {
      const automatic = system.matches ? 'dark' : 'light';
      document.documentElement.dataset.theme = choice === 'auto' ? automatic : choice;
      document.dispatchEvent(new Event('appearance'));
    }

    system.addEventListener('change', show);
    document.addEventListener('DOMContentLoaded', () => {
      const select = document.getElementById('appearance');
      select.value = choice;
      select.addEventListener('change', () => {
        choice = select.value;
        storage.setItem(KEY, choice);
        show();
      });
    });
    show();
  }

  if (typeof module === 'object' && module.exports) module.exports = { start };
  else start({ document: root.document, storage: root.localStorage,
    system: root.matchMedia('(prefers-color-scheme: dark)') });
})(this);
