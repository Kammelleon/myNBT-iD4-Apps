// SPDX-License-Identifier: GPL-3.0-only
// the order of the app list: new apps first, then the ones that changed last
(function (root) {
  const HOUR = 3600000;

  // apps that changed within the same hour of the day belong to one round of work and keep app.json's order; published is
  // when the newest release of an app came out that is installed from its own project's releases
  function inOrder(apps, published = () => undefined) {
    const time = text => Math.floor((Date.parse(text ?? '') || 0) / HOUR);
    const last = new Map(apps.map(app => [app, Math.max(time(app.changed), time(published(app)))]));
    return [...apps].sort((a, b) => Boolean(b.isNew) - Boolean(a.isNew) || last.get(b) - last.get(a) || a.order - b.order);
  }

  if (typeof module === 'object' && module.exports) module.exports = { inOrder };
  else root.appOrder = { inOrder };
})(this);
