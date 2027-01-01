// SPDX-License-Identifier: GPL-3.0-only
// keeps the phone awake while work runs, and tells after a locked screen what is certain and what is not
const { SYSTEM } = require('#nbt/access');
const { InstallError } = require('#nbt/errors');

const LIMIT_MS = 5000;
const SSH = ['installer:ssh-unlock', 'installer:ssh-restore', 'installer:ssh-force-close'];
const CHANGES = ['install', 'uninstall', 'select-slot', 'remove-slot'];
const AGAIN = 'Interrupted. Connect again to see what is on the head unit.';
const CHECK = 'Interrupted. Press Check SSH before you try again.';
const UNCONFIRMED = 'Restart not confirmed. The app was interrupted. Connect again and look before you try again.';
const NOT_SENT = 'Restart not sent. The app was not in front. Open it and try again.';

function interrupted(channel, args, error, lost) {
  if (SSH.includes(channel)) return `${CHECK} (${error})`;
  if (channel === 'installer:restart' && lost) return UNCONFIRMED;
  if (channel === 'installer:operate' && lost && CHANGES.includes(args?.operation)) return AGAIN;
  return error;
}

function within(work, limit) {
  let timer;
  const late = new Promise((_, reject) => { timer = setTimeout(() => reject(new Error('No answer.')), limit); });
  return Promise.race([work, late]).finally(() => clearTimeout(timer));
}

// the open SSH session: check() ends it when the head unit does not answer in time
function openSession(limit) {
  let session = null;

  const watch = connect => async (options, log, lost) => {
    const mine = {};
    let gone = false;
    mine.end = () => {
      if (gone) return;
      gone = true;
      if (session === mine) session = null;
      lost?.();
    };
    mine.remote = await connect(options, log, mine.end);
    if (!gone) session = mine;
    return mine.remote;
  };

  async function check() {
    const current = session;
    if (!current) return;
    try {
      await within(current.remote.execute(SYSTEM, { timeout: limit / 1000, check: true }), limit);
    } catch {
      current.end();
      current.remote.close();
    }
  }
  return { check, current: () => session, watch };
}

function sessionGuard({ post, limit = LIMIT_MS }) {
  const { check, current, watch } = openSession(limit);
  const locks = new Set();
  let running = 0;
  let pauses = 0;
  let behind = false;

  function release() {
    for (const lock of locks) lock.release();
    locks.clear();
  }

  function pause(lock) {
    behind = true;
    pauses += 1;
    locks.add(lock);
    if (!running) release();
  }

  // while work runs the check waits for its end, because a command beside a copy could disturb it
  async function resume() {
    behind = false;
    if (!current() || running) return;
    post({ kind: 'event', name: 'phone:checking', data: true });
    await check();
    post({ kind: 'event', name: 'phone:checking', data: false });
  }

  const inFront = action => async (...args) => {
    if (behind) throw new InstallError(NOT_SENT);
    return action(...args);
  };

  const wrap = (channel, listener) => async (args, peer) => {
    const [before, had] = [pauses, current()];
    running += 1;
    try {
      const answer = await listener(args, peer);
      if (!answer?.error || pauses === before) return answer;
      await check();
      return { error: interrupted(channel, args, answer.error, Boolean(had) && current() !== had) };
    } finally {
      running -= 1;
      if (!running) release();
    }
  };
  return { inFront, pause, resume, watch, wrap };
}

module.exports = { sessionGuard };
