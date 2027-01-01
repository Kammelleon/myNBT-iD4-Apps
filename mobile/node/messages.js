// SPDX-License-Identifier: GPL-3.0-only
// passes the page's messages on; a request that fails outside the Manager's own checks is answered with the error
function pageMessages({ app, native, post, refresh }) {
  return async message => {
    if (message.kind === 'answer') return native.answer(message);
    try {
      await refresh();
      await app.call(message);
    } catch (error) {
      app.journal.failure('Request failed', error);
      post({ kind: 'reply', id: message.id, error: error.message });
    }
  };
}

module.exports = { pageMessages };
