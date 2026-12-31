// SPDX-License-Identifier: GPL-3.0-only
// the system for the Manager's handlers; the page's messages arrive in call(), and guard() may replace a listener
function phoneHost({ post, openLink, share, confirm, fetch }, guard = (_channel, listener) => listener) {
  const handlers = new Map();
  const peer = {
    trusted: true, window: null, gone: () => false, send: (name, data) => post({ kind: 'event', name, data }),
  };
  const host = {
    handle: (channel, listener) => handlers.set(channel, guard(channel, listener)),
    fetch, openLink,
    openFolder: share,
    confirmForceClose: (_window, details) => confirm(details),
  };
  async function call({ id, channel, args }) {
    const listener = handlers.get(channel);
    const { value, error } = listener ? await listener(args, peer) : { error: 'Unknown request.' };
    post({ kind: 'reply', id, value, error });
  }
  return { host, call };
}

module.exports = { phoneHost };
