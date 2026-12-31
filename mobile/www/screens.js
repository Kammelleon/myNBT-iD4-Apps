// SPDX-License-Identifier: GPL-3.0-only
// the phone's own dialogs, in the Manager's look, and their place in front of its requests
{
  const { dialog, element, list } = window.phoneDialog;
  const { ipcRenderer } = window.phoneBridge.require();
  const SEEN = 'local-network-explained';
  const TRY_AGAIN_MS = 1000;
  const PATIENCE_MS = 2500;

  async function invoke(channel, args) {
    const { value, error } = await ipcRenderer.invoke('phone:' + channel, args);
    if (error) throw new Error(error);
    return value;
  }

  const pause = ms => new Promise(done => setTimeout(done, ms));

  const screens = {
    explain: () => dialog('network-reason', 'Allow access to your network', [
      element('p', 'To reach your car, the app needs access to devices on your network.'),
      window.iosQuestion(),
    ], [['Continue', true, 'primary']]).answer,

    // the phone's question stands in front at first, so the steps come only when the answer takes longer
    async off(ready) {
      const until = Date.now() + PATIENCE_MS;
      while (Date.now() < until) {
        await pause(TRY_AGAIN_MS / 4);
        if (await ready()) return true;
      }
      const { answer, close } = dialog('network-off', 'The app cannot reach your network', [
        element('p', 'If iOS is asking, choose Allow. Otherwise turn the access on:'),
        list(['Open the settings of this app with the button below.', 'Turn on Local Network.',
          'Come back to the app.']),
        element('p', 'The app goes on by itself once access is on.'),
      ], [['Cancel', false], ['Open Settings', () => window.phoneTransport.openSettings?.(), 'primary']]);
      let waiting = true;
      answer.then(() => { waiting = false; });
      (async () => {
        while (waiting) {
          await pause(TRY_AGAIN_MS);
          if (waiting && await ready().catch(() => false)) close(true);
        }
      })();
      return answer;
    },

    adapter: () => dialog('adapter-help', 'Connect the phone to the car', [
      element('p', 'The phone has no address on the car\'s network yet.'),
      list(['Turn on the ignition and plug the ENET adapter into the OBD socket.',
        'Wi-Fi adapter: join its Wi-Fi in the phone\'s settings. Stay connected when the phone finds no internet.',
        'Cable: plug it into the phone and wait a moment.', 'Try again.']),
      element('p', 'Use a Wi-Fi adapter with its own password. Anyone nearby can join one without.',
        'ssh-note-warning'),
    ], [['OK', true, 'primary']]).answer,

    car({ vinEnd, before }) {
      const which = vinEnd ? 'The VIN of this car ends in ' + vinEnd + '.' :
        'This car did not say its VIN. The app knows it only by the SSH key of its head unit, a weaker sign.';
      const last = before ? 'The car you used last ends in ' + before + '.' : 'This is the first car for the app.';
      return dialog('car-question', 'Is this your car?', [element('p', which, 'ssh-note-warning'), element('p', last),
        element('p', 'A phone can join the adapter of another car by itself. Go on only if this is yours.')],
      [['No', false], ['Yes, my car', true, 'primary']]).answer;
    },
  };

  ipcRenderer.on('phone:car', async (_event, { id, ...car }) =>
    invoke('car-answer', { id, yes: await screens.car(car) === true }));
  const api = window.withPermission({ api: window.installer, access: () => invoke('access'), screens,
    memory: { get: () => window.phoneTransport.asksForNetwork === false || localStorage.getItem(SEEN),
      set: () => localStorage.setItem(SEEN, 'yes') } });
  const shown = () => document.body.classList.add('started');
  window.installer = { ...api, initialize: () => api.initialize().finally(shown) };
}
