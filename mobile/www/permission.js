// SPDX-License-Identifier: GPL-3.0-only
// explains the phone's question about the local network before it comes, and what to do when access is off
(root => {
  // these reach the car's network before a connection exists
  const REACHING = ['sshState', 'unlockSsh', 'restoreSsh', 'checkAccess', 'connect', 'search', 'searchWifi'];
  const NO_ACCESS = 'The app has no access to devices on your network, so it cannot reach the car.';
  const NO_CAR = /^No (ENET (gateway|link)|SSH server)/;

  // access() answers on or off; screens.off(ready) shows the steps until ready() says yes or the person gives up
  function withPermission({ api, access, screens, memory }) {
    const ready = async () => await access() !== 'off';

    async function allow() {
      if (!memory.get()) {
        await screens.explain();
        memory.set();
      }
      if (!await ready() && !await screens.off(ready)) throw new Error(NO_ACCESS);
    }

    async function explainAdapter(error) {
      if (!NO_CAR.test(error.message)) return;
      const adapters = await api.adapters().catch(() => null);
      if (adapters && !adapters.some(({ linkLocal }) => linkLocal)) screens.adapter();
    }

    const guarded = name => async options => {
      await allow();
      try {
        return await api[name](options);
      } catch (error) {
        await explainAdapter(error);
        throw error;
      }
    };
    return { ...api, ...Object.fromEntries(REACHING.filter(name => api[name]).map(name => [name, guarded(name)])) };
  }

  root.withPermission = withPermission;
})(globalThis);
