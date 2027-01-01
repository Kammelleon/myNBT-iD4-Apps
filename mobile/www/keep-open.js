// SPDX-License-Identifier: GPL-3.0-only
// asks to keep the app open while the head unit is changed; an iPhone app cannot stop anyone from leaving it
{
  const KEEP = 'Keep this open until it is finished.';
  const SEARCHING = 'Searching for the car. This can take half a minute.';
  const CHECKING = 'Checking the connection…';
  const CHANGES = ['install', 'uninstall', 'select-slot', 'remove-slot'];
  const { ipcRenderer } = window.phoneBridge.require();
  const bar = document.createElement('p');
  bar.id = 'keep-open';
  bar.role = 'status';
  bar.hidden = true;
  document.body.append(bar);
  let running = 0;

  function show(text) {
    bar.textContent = text;
    bar.className = text === KEEP ? 'warning' : '';
    bar.hidden = !text;
  }

  const kept = (work, changes = () => true) => async options => {
    if (!changes(options)) return work(options);
    show(KEEP);
    if (++running === 1) window.phoneTransport.work?.(true);
    try {
      return await work(options);
    } finally {
      if (--running === 0) {
        window.phoneTransport.work?.(false);
        show('');
      }
    }
  };

  const api = window.installer;
  const always = ['restart', 'unlockSsh', 'restoreSsh', 'forceCloseSsh'].map(name => [name, kept(api[name])]);
  window.installer = { ...api, ...Object.fromEntries(always),
    operate: kept(api.operate, options => CHANGES.includes(options?.operation)) };

  ipcRenderer.on('phone:searching', (_event, searching) => show(searching ? SEARCHING : running ? KEEP : ''));
  ipcRenderer.on('phone:checking', (_event, checking) => {
    show(checking ? CHECKING : '');
    for (const part of document.querySelectorAll('.sidebar, main')) part.inert = checking;
  });
}
