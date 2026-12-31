// SPDX-License-Identifier: GPL-3.0-only
// stands in for Electron in the Manager's preload.js: requests and events travel over the phone's transport
(root => {
  function createBridge({ send, onMessage }) {
    const waiting = new Map();
    const listeners = new Map();
    let last = 0;
    onMessage(({ kind, id, name, data, value, error }) => {
      if (kind === 'event') {
        for (const listener of listeners.get(name) ?? []) listener(null, data);
      } else if (waiting.has(id)) {
        waiting.get(id)({ value, error });
        waiting.delete(id);
      }
    });
    const ipcRenderer = {
      invoke: (channel, args) => new Promise(resolve => {
        last += 1;
        const id = last;
        waiting.set(id, resolve);
        Promise.resolve(send({ id, channel, args })).catch(error => {
          waiting.delete(id);
          resolve({ error: error.message });
        });
      }),
      on: (channel, listener) => listeners.set(channel, [...listeners.get(channel) ?? [], listener]),
    };
    const contextBridge = { exposeInMainWorld: (name, api) => { root[name] = api; } };
    return { require: () => ({ contextBridge, ipcRenderer }) };
  }

  root.createBridge = createBridge;
  if (root.phoneTransport) root.phoneBridge = createBridge(root.phoneTransport);
})(globalThis);
