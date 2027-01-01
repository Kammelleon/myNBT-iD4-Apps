// SPDX-License-Identifier: GPL-3.0-only
// carries the page's requests to the preview server on this computer
(() => {
  for (const name of ['measure.js', 'drive.js']) {
    const script = document.createElement('script');
    script.src = name;
    script.async = false;
    document.head.append(script);
  }
  const events = new EventSource('/events');
  const connected = new Promise(resolve => events.addEventListener('open', resolve, { once: true }));
  globalThis.phoneTransport = {
    onMessage: listener => { events.onmessage = ({ data }) => listener(JSON.parse(data)); },
    async send(message) {
      await connected;
      const response = await fetch('/call', { method: 'POST', body: JSON.stringify(message),
        headers: { 'content-type': 'application/json' } });
      if (!response.ok) throw new Error('The preview server answered ' + response.status + '.');
    },
  };
})();
