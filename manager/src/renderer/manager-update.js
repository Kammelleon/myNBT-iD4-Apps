// SPDX-License-Identifier: GPL-3.0-only
// the notice about a newer Apps Manager: offer it, download it in the background, restart into it
(function () {
  const byId = id => document.getElementById('manager-update' + id);
  const RELEASES_PAGE = 'https://github.com/Kammelleon/myNBT-iD4-Apps/releases';
  const PHASES = {
    offered: { title: version => `Version ${version} of the Apps Manager is available`, yes: 'Download now',
      no: 'Later',
      text: 'It downloads in the background, so you can go on using the Manager.' },
    manual: { title: version => `Version ${version} of the Apps Manager is available`, yes: 'Open releases page',
      no: 'Later', text: 'This copy cannot replace itself: get the new version from the releases page.' },
    downloading: { title: version => `Downloading version ${version}` },
    ready: { title: version => `Version ${version} is ready`, yes: 'Restart now', no: 'Later',
      text: 'The Manager closes, the new version opens and takes the place of the old file.' },
    restarting: { title: version => `Starting version ${version}…`,
      text: 'This can take a minute. This window closes once the new one is open.' },
    failed: { title: () => 'The update did not work', yes: 'Try again', no: 'Close' },
    updated: { title: () => 'The Apps Manager was updated', no: 'Close' },
  };
  const api = window.installer;
  let phase;
  let offer;
  let detail = '';
  let busy = false;
  let hold = () => {};
  let redraw = () => {};
  let answer;
  const answered = new Promise(resolve => { answer = resolve; });

  function show() {
    byId('').hidden = !phase;
    if (!phase) return;
    const { title, text, yes, no } = PHASES[phase];
    const waits = phase === 'ready' && busy;
    byId('').dataset.phase = phase;
    byId('-title').textContent = title(offer?.version);
    byId('-text').textContent = waits ? 'You can restart when the current operation is finished.' :
      detail || text || '';
    byId('-bar').hidden = phase !== 'downloading';
    byId('-changes').hidden = !['offered', 'manual', 'ready'].includes(phase) || !offer.notes;
    byId('-page').hidden = phase !== 'failed';
    byId('-yes').hidden = !yes || !offer;
    byId('-yes').textContent = yes ?? '';
    byId('-yes').disabled = waits;
    byId('-no').hidden = !no;
    byId('-no').textContent = no ?? '';
  }

  function turn(next, text = '') {
    phase = next;
    detail = text;
    show();
  }

  function progress(part) {
    if (phase !== 'downloading') return;
    byId('-bar').value = part * 100;
    byId('-text').textContent = Math.floor(part * 100) + '%';
  }

  async function download() {
    turn('downloading');
    progress(0);
    try {
      await api.downloadUpdate();
      turn('ready');
    } catch (error) {
      turn('failed', error.message + ' This version keeps working.');
    }
  }

  async function restart() {
    hold(true);
    turn('restarting');
    try {
      await api.restartForUpdate();
    } catch (error) {
      hold(false);
      turn('failed', error.message + ' This version keeps working.');
    }
  }

  // quiet without the internet: only a version that can be had, or an update that failed, is worth a notice
  async function start(version, onHold, onAnswer) {
    hold = onHold;
    redraw = onAnswer;
    try {
      const result = await api.checkUpdate();
      offer = result?.offer;
      if (offer) {
        byId('-notes').textContent = window.releases.plainNotes(offer.notes);
        offerAgain();
      } else if (result?.replaced) turn('updated', `This is version ${version}.`);
    } catch (error) {
      turn('failed', error.message);
    } finally {
      answer();
      redraw();
    }
  }

  function offerAgain() {
    turn(offer.manual ? 'manual' : offer.ready ? 'ready' : 'offered');
  }

  const openPage = () => api.openLink(RELEASES_PAGE).catch(error => turn('failed', error.message));
  byId('-yes').addEventListener('click', () => {
    if (phase === 'manual') return openPage();
    return phase === 'ready' ? restart() : download();
  });
  // the home screen offers it again, so it redraws once the notice is gone
  byId('-no').addEventListener('click', () => {
    turn();
    redraw();
  });
  byId('-page').addEventListener('click', openPage);
  api.onUpdateProgress(progress);

  // newer: app updates wait for this Manager to be updated, on every system
  window.managerUpdate = { start, answered, newer: () => Boolean(offer), open: () => Boolean(phase), offerAgain,
    show: on => { busy = on; show(); } };
})();
