// SPDX-License-Identifier: GPL-3.0-only
// the version card of an app that is installed from its own project's GitHub releases
(function () {
  const byId = id => document.getElementById(id);
  const { releaseState, plain } = window.releaseVersions;
  const lists = new Map();
  const choices = new Map();

  const known = app => lists.get(app.id)?.releases ?? [];
  const chosen = app => known(app).find(({ version }) => version === choices.get(app.id)) ?? known(app)[0];

  function day(published) {
    const date = new Date(published);
    return Number.isNaN(date.getTime()) ? '' : date.toLocaleDateString('en-GB', { day: 'numeric', month: 'short', year: 'numeric' });
  }

  function optionText({ version, published, downloaded }, index) {
    return [version, day(published), index === 0 ? 'newest' : '', downloaded ? 'on this PC' : ''].filter(Boolean).join(' · ');
  }

  // Markdown as plain lines: links keep their text
  const plainNotes = notes => notes.replace(/\[([^\]]*)\]\([^)]*\)/g, '$1').replace(/[`*#]/g, '').trim();

  function headUnitText(installed, state) {
    if (!installed) return '';
    const text = { current: 'the newest version', older: 'a newer version is out', other: 'not one of these releases' }[state];
    return 'On the head unit: ' + plain(installed) + (text ? ', ' + text : '');
  }

  function listText(list) {
    if (!list) return 'Looking for versions on GitHub…';
    if (!list.problem) return list.releases.length ? '' : 'Press Check for new versions.';
    return list.releases.length ? 'GitHub can\'t be reached now. These are the versions found last time.' :
      'GitHub can\'t be reached. Connect this PC to the internet once to download a version.';
  }

  function show(app, { installed, busy }) {
    const card = byId('releases');
    card.hidden = !app.releases;
    if (card.hidden) return;
    const list = lists.get(app.id);
    const release = chosen(app);
    const choice = byId('release-version');
    choice.replaceChildren(...known(app).map((entry, index) => new Option(optionText(entry, index), entry.version)));
    if (release) choice.value = release.version;
    choice.disabled = busy || !release;
    byId('release-head-unit').textContent = headUnitText(installed, releaseState(installed, known(app)));
    byId('release-note').textContent = listText(list);
    byId('release-source').textContent = 'Made by ' + app.releases.repository.split('/')[0] + ', not by myNBT. Install ' +
      'downloads it from github.com/' + app.releases.repository + ' and checks it against GitHub\'s checksum. Free for noncommercial use.';
    byId('release-changes').hidden = !release?.notes;
    byId('release-notes').textContent = release ? plainNotes(release.notes) : '';
    byId('release-download').disabled = busy || !release || release.downloaded;
    byId('release-download').textContent = release?.downloaded ? 'On this PC' : 'Download for later';
    byId('release-check').disabled = busy;
  }

  window.releases = {
    show,
    state: (app, installed) => app.releases ? releaseState(installed, known(app)) : 'none',
    chosen: app => app.releases ? chosen(app)?.version : undefined,
    differs: (app, installed) => Boolean(chosen(app)) && plain(installed) !== chosen(app).version,
    isUpdate: (app, installed) => releaseState(installed, known(app)) === 'older' && chosen(app) === known(app)[0],
    choose: (app, version) => choices.set(app.id, version),
    update: (app, list) => lists.set(app.id, list),
  };
})();
