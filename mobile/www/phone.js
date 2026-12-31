// SPDX-License-Identifier: GPL-3.0-only
// an app's page opens at its top, and Back returns to the place in the list where it was opened
(() => {
  const app = document.getElementById('app');
  let list = 0;
  let last = 0;
  window.addEventListener('scroll', () => { if (app.hidden) last = window.scrollY; }, { passive: true });
  document.getElementById('apps').closest('#intro').addEventListener('click', () => { list = last; }, true);
  new MutationObserver(() => window.scrollTo(0, app.hidden ? list : 0)).observe(app, { attributeFilter: ['hidden'] });
})();
