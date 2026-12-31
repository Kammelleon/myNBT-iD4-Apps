// SPDX-License-Identifier: GPL-3.0-only
// carries the page's requests to Node inside the app, and Node's requests to the phone's system
(() => {
  const phone = window.Capacitor;
  let listener = () => {};
  const isAndroid = phone.getPlatform() === 'android';
  const send = message => phone.nativePromise('Nodejs', 'send', { eventName: 'page', args: [message] });
  const ready = new Promise(resolve => {
    phone.addListener('Nodejs', 'ready', resolve);
    phone.nativePromise('Nodejs', 'isReady').then(answer => { if (answer.ready) resolve(); });
  });

  async function ask({ id, name, args }) {
    try {
      await send({ kind: 'answer', id, value: await phone.nativePromise('PhoneHost', name, args) });
    } catch (error) {
      await send({ kind: 'answer', id, error: error.message });
    }
  }

  // Android keeps the app on one network, so it has to know which one leads to the car
  async function useAdapter(args) {
    if (!isAndroid || !args || !('localAddress' in args)) return;
    await phone.nativePromise('PhoneHost', 'useAdapter', { address: args.localAddress ?? '' }).catch(() => {});
  }

  // DARK means light signs for a dark page; older Android WebViews leave the strips behind the bars to the window
  async function setStatusBar(theme) {
    await phone.nativePromise('SystemBars', 'setStyle', { style: theme === 'dark' ? 'DARK' : 'LIGHT' });
    if (!isAndroid) return;
    const colour = getComputedStyle(document.documentElement).getPropertyValue('--page').trim();
    await phone.nativePromise('PhoneHost', 'windowColour', { colour });
  }

  phone.addListener('Nodejs', 'message', ({ eventName, args }) => {
    if (eventName !== 'page') return;
    const [message] = args;
    if (message.kind === 'native') ask(message);
    else listener(message);
  });
  globalThis.phoneTransport = {
    // only iOS asks before an app may reach the local network
    asksForNetwork: !isAndroid,
    // Android stops an app behind a locked screen unless it says that it works
    work: isAndroid ? on => phone.nativePromise('PhoneHost', 'work', { on }).catch(() => {}) : undefined,
    openSettings: () => phone.nativePromise('PhoneHost', 'openSettings', {}),
    setStatusBar,
    onMessage: heard => { listener = heard; },
    send: async message => {
      await ready;
      await useAdapter(message.args);
      await send(message);
    },
  };
})();
