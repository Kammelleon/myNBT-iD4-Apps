// SPDX-License-Identifier: GPL-3.0-only
// asks the person on the page about the car; a new question answers the one before it with no
const { randomUUID } = require('node:crypto');

function createQuestion(post) {
  let open = null;

  function answer({ id, yes } = {}) {
    if (open?.id !== id) return;
    open.resolve(yes === true);
    open = null;
  }

  function ask(car) {
    if (open) answer({ id: open.id, yes: false });
    return new Promise(resolve => {
      open = { id: randomUUID(), resolve };
      post({ kind: 'event', name: 'phone:car', data: { id: open.id, ...car } });
    });
  }
  return { answer, ask };
}

module.exports = { createQuestion };
