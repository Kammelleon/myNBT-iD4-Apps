// SPDX-License-Identifier: GPL-3.0-only
// every installed app that has an update, checked and installed one after the other, and the box above the app list
(function (root) {
  // a failure leaves the rest to go on, a lost connection stops them
  async function inTurn(apps, run, { going, before = () => {} }) {
    const done = [], failed = [];
    for (const [index, app] of apps.entries()) {
      if (!going()) break;
      before(app, index);
      try {
        await run(app);
        done.push(app);
      } catch (error) {
        failed.push({ app, error });
      }
    }
    return { done, failed };
  }

  // what the head unit has wins over what was detected, and that over the default
  const keptSettings = (fields, saved, detected) =>
    Object.fromEntries(fields.map(({ key, value }) => [key, saved?.[key] ?? detected?.[key] ?? value]));

  const many = count => count + (count === 1 ? ' app' : ' apps');

  // report: what is under way or how it ended; without one the box only offers the updates
  // held: the Manager is updated first; offer: its notice was closed, so the box brings it back
  function show(report, { connected, held, offer, count, disabled }) {
    const byId = id => document.getElementById('update-all' + id);
    const shown = held ? { title: 'Update the Apps Manager first', text: 'App updates show after it.' } : report;
    byId('').hidden = !connected || !(shown || count);
    byId('-title').textContent = shown?.title ?? many(count) + (count === 1 ? ' has an update' : ' have updates');
    byId('-text').textContent = shown ? shown.text ?? '' : 'They are updated one after the other.';
    byId('-bar').hidden = shown?.part === undefined;
    byId('-bar').value = 100 * (shown?.part ?? 0);
    const button = byId('-start');
    button.hidden = held ? !offer : !count || shown?.part !== undefined;
    button.disabled = !held && disabled;
    button.textContent = held ? 'Show the Manager update' : 'Update all (' + count + ')';
  }

  if (typeof module === 'object' && module.exports) module.exports = { inTurn, keptSettings, many };
  else root.updateAll = { inTurn, keptSettings, many, show };
})(this);
