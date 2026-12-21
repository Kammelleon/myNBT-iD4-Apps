// SPDX-License-Identifier: GPL-3.0-only
// serialize Manager writes and defer deletion until the loaded plugin has gone
const { randomUUID } = require('node:crypto');
const { InstallError } = require('./errors');
const { HMI, PLUGIN, RT } = require('./phone/paths');

const RAM = '/fs/ram3';
const LOCK = RAM + '/mynbt-manager.lock';
const REQUIRED = 'Restart required. Restart the NBT and reconnect to finish removal.';

function command(session, text, check = true) {
  return session.execute(text, { stdin: Buffer.alloc(0), timeout: 30, check });
}

async function exists(session, path) {
  const { code } = await command(session, `test -e '${path}'`, false);
  if (code !== 0 && code !== 1) throw new InstallError('Cannot check ' + path);
  return code === 0;
}

async function exclusive(session, action, log) {
  const owner = LOCK + '/' + randomUUID();
  const result = await command(session, `mkdir '${LOCK}' && mkdir '${owner}'`, false);
  if (result.code !== 0) {
    if (!await exists(session, LOCK)) throw new InstallError('Cannot lock the head unit.');
    throw new InstallError('Another Manager holds the lock. If abandoned, restart the NBT manually and reconnect.');
  }
  try {
    return await action();
  } finally {
    try {
      // no rmdir on the head unit; only the owner's own lock is removed
      await command(session, `test -d '${owner}' && rm -r '${LOCK}'`);
    } catch {
      log('Lock release not confirmed. A manual NBT restart clears an abandoned lock.');
    }
  }
}

function waiting(log) {
  log(REQUIRED);
  return { restartRequired: true, installed: false, flags: {} };
}

function removal(app, nbt, log) {
  const session = nbt.transport;
  const phone = app.payloadFolder === 'phone';
  const key = phone ? 'phone' : app.id;
  if (!/^[a-z0-9-]+$/.test(key)) throw new InstallError('Unknown package.');
  const marker = '/.mynbt-remove-' + key;
  const pending = HMI + marker;
  const live = RAM + marker;
  const manifest = phone ? PLUGIN + '/NbtAndroidAuto.manifest' : nbt.paths.managedPath(nbt.paths.MANIFEST);

  async function disable() {
    if (!phone && await nbt.directoryExists()) await nbt.validateFiles();
    await command(session, `touch '${live}' && touch '${pending}'`);
    if (phone) {
      await nbt.run(`test ! -d '${RT}' || touch '${RT}/disabled'`);
      await nbt.run(`rm -f '${manifest}'`);
    } else {
      await nbt.remove('armed');
      await nbt.remove(nbt.paths.MANIFEST);
    }
    return waiting(log);
  }

  async function resume() {
    if (!await exists(session, pending)) return;
    // another installer put the app back, or the removal stopped before it changed anything: what is there now stays
    if (await exists(session, manifest)) {
      await command(session, `rm -f '${pending}' && rm -f '${live}'`);
      return log('The app is on the head unit again, so its removal is cancelled.');
    }
    if (await exists(session, live)) return waiting(log);
    await command(session, `test -d '${RAM}' && test ! -e '${live}'`);
    await app.uninstall(nbt, log);
    await command(session, `rm -f '${pending}'`);
  }

  async function status() {
    if (await exists(session, pending)) {
      const state = await exclusive(session, resume, log);
      if (state) return state;
    }
    return app.status(nbt, log);
  }

  function write(operation, action) {
    return exclusive(session, async () => {
      if (operation === 'uninstall') {
        // an app can have a reason to stay for now, and says it in the error
        await app.beforeRemoval?.(nbt, log);
        return disable();
      }
      if (await exists(session, pending)) throw new InstallError(REQUIRED);
      return action();
    }, log);
  }

  return { status, write };
}

module.exports = { exclusive, removal };
