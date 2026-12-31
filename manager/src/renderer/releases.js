// SPDX-License-Identifier: GPL-3.0-only
// the version card of an app that is installed from its own project's GitHub releases
(function () {
  const byId = id => document.getElementById(id);
  const { releaseState, plain } = window.releaseVersions;
  const lists = new Map();
  const choices = new Map();
  const checking = new Set();

  const known = app => lists.get(app.id)?.releases ?? [];
  const chosen = app => known(app).find(({ version }) => version === choices.get(app.id)) ?? known(app)[0];

  function day(published) {
    const date = new Date(published);
    return Number.isNaN(date.getTime()) ? '' : date.toLocaleDateString('en-GB', { day: 'numeric', month: 'short', year: 'numeric' });
  }

  // the day with the hour and minute, in this PC's time zone
  function moment(published) {
    const date = new Date(published);
    return day(published) && day(published) + ', ' + date.toLocaleTimeString('en-GB', { hour: '2-digit', minute: '2-digit' });
  }

  function optionText({ version, published, downloaded }, index) {
    return [version, moment(published), index === 0 ? 'newest' : '', downloaded ? 'downloaded' : ''].filter(Boolean).join(' · ');
  }

  // Markdown as plain lines: links keep their text
  const plainNotes = notes => notes.replace(/\[([^\]]*)\]\([^)]*\)/g, '$1').replace(/[`*#]/g, '').trim();

  const TITLES = { older: 'A newer version is available', current: 'You have the newest version' };

  // what the head unit has next to the newest release; state is missing without a head unit
  function showState(app, state) {
    const [newest] = known(app);
    const box = byId('release-state');
    box.hidden = !state || Boolean(state.error) || !newest;
    if (box.hidden) return;
    // files left by an install that stopped are no installed version
    const complete = state.installed && (state.flags.armed || state.flags.older);
    const compared = complete ? releaseState(state.version, known(app)) : 'none';
    const version = plain(state.version);
    const listed = known(app).find(entry => entry.version === version);
    box.dataset.state = compared;
    byId('release-state-title').textContent = TITLES[compared] ?? '';
    byId('release-installed').textContent = !state.installed ? 'nothing yet' :
      [version || 'unknown version', complete ? moment(listed?.published) : 'incomplete'].filter(Boolean).join(' · ');
    byId('release-available').textContent = [newest.version, moment(newest.published)].filter(Boolean).join(' · ');
  }

  function checkedText({ checked }) {
    return 'Checked ' + moment(checked) + '.';
  }

  function listText(list, looking) {
    if (looking || !list) return 'Looking for versions on GitHub…';
    if (!list.problem) return list.releases.length ? checkedText(list) : 'Press Check for new versions.';
    return (list.asked ? 'The check failed: ' : '') + (list.releases.length ?
      'GitHub can\'t be reached. These are the versions found last time.' :
      'GitHub can\'t be reached. Connect this PC to the internet once to download a version.');
  }

  function show(app, { state, busy }) {
    const card = byId('releases');
    card.hidden = !app.releases;
    if (card.hidden) return;
    const list = lists.get(app.id);
    const release = chosen(app);
    const choice = byId('release-version');
    choice.replaceChildren(...known(app).map((entry, index) => new Option(optionText(entry, index), entry.version)));
    if (release) choice.value = release.version;
    choice.disabled = busy || !release;
    showState(app, state);
    const note = byId('release-note');
    note.textContent = listText(list, checking.has(app.id));
    note.classList.toggle('failed', Boolean(list?.problem && list.asked) && !checking.has(app.id));
    byId('release-changes').hidden = !release?.notes;
    byId('release-notes').textContent = release ? plainNotes(release.notes) : '';
    byId('release-download').disabled = busy || !release;
    byId('release-download').hidden = Boolean(release?.downloaded);
    const check = byId('release-check');
    check.disabled = busy || checking.has(app.id);
    check.setAttribute('aria-busy', String(checking.has(app.id)));
    check.textContent = checking.has(app.id) ? 'Checking…' : 'Check for new versions';
  }

  window.releases = {
    show,
    plainNotes,
    state: (app, installed) => app.releases ? releaseState(installed, known(app)) : 'none',
    chosen: app => app.releases ? chosen(app)?.version : undefined,
    newest: app => app.releases ? known(app)[0]?.version : undefined,
    // an app that comes from its project's releases was last updated with the newest of them
    published: app => app.releases && known(app)[0]?.published,
    updated: app => app.updated ? day(app.updated) : moment(known(app)[0]?.published),
    differs: (app, installed) => Boolean(chosen(app)) && plain(installed) !== chosen(app).version,
    isUpdate: (app, installed) => releaseState(installed, known(app)) === 'older' && chosen(app) === known(app)[0],
    choose: (app, version) => choices.set(app.id, version),
    // asked: the user pressed the button; the check at the start stays quiet, a PC in the car has no internet
    update: (app, list, asked = false) => lists.set(app.id, { ...list, asked }),
    checking: (app, on) => on ? checking.add(app.id) : checking.delete(app.id),
  };
})();
