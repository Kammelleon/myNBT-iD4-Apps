// SPDX-License-Identifier: GPL-3.0-only
// put a downloaded Manager in the place of the running one. Windows keeps the exe of a running portable app locked,
// so on every system the new version starts from its download and replaces the old one after that has closed
const { execFile, spawn } = require('node:child_process');
const { createReadStream } = require('node:fs');
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { dirname, join } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { InstallError } = require('#nbt/errors');

// names the file to replace in the new version's environment
const REPLACES = 'MYNBT_MANAGER_FILE';
const START_LIMIT = 120000;
const UNLOCK_LIMIT = 60000;
const PAUSE = 200;

const incoming = exe => exe + '.mynbt-update';
const marker = folder => join(folder, 'started');

async function holds(path, sha256) {
  const hash = createHash('sha256');
  try {
    for await (const chunk of createReadStream(path)) hash.update(chunk);
  } catch (error) {
    if (error.code === 'ENOENT') return false;
    throw error;
  }
  return hash.digest('hex') === sha256;
}

// an unfinished copy next to the Manager is of no use to anyone
const dropIncoming = exe => fs.rm(incoming(exe), { recursive: true, force: true }).catch(() => {});

// without it a power loss soon after the update could leave an empty file
async function flush(path) {
  const file = await fs.open(path, 'r+');
  await file.sync().finally(() => file.close());
}

async function checkWritable(exe) {
  try {
    await fs.writeFile(incoming(exe), '');
  } catch {
    throw new InstallError('This PC doesn\'t let the Manager change files in its folder, ' + dirname(exe) + '.');
  } finally {
    await dropIncoming(exe);
  }
}

// cwd: without it the new program would keep the old one's temporary folder in use
function launch(file, exe, platform = process.platform) {
  const child = spawn(file, process.argv.slice(1), { cwd: dirname(exe), detached: true, stdio: 'ignore',
    env: { ...process.env, [REPLACES]: exe } });
  const ended = new Promise((_, reject) => {
    child.once('error', reject);
    child.once('exit', () => reject(new Error('it closed again')));
  });
  child.unref();
  return { ended, stop: () => new Promise(resolve => {
    if (platform === 'win32') return execFile('taskkill', ['/PID', String(child.pid), '/T', '/F'], () => resolve());
    // detached: it leads its own process group
    try {
      process.kill(-child.pid, 'SIGKILL');
    } catch { /* already gone */ }
    resolve();
  }) };
}

async function seen(path, limit) {
  for (let waited = 0; waited < limit; waited += PAUSE) {
    if (await fs.access(path).then(() => true, () => false)) return;
    await delay(PAUSE);
  }
  throw new Error('it did not answer');
}

// a copy that could not be written whole or does not match the release must not take the old file's place
async function copyFile(file, to, sha256) {
  await fs.copyFile(file, to);
  await flush(to);
  if (!await holds(to, sha256)) throw new InstallError('The new version was damaged while it was copied.');
}

// resolves once the new version runs; until then nothing the old one needs is touched.
// copy: for a Mac app, a folder whose disk image was checked before it was unpacked
async function startNew({ exe, file, program: run = file, sha256, folder, copy = copyFile, start = launch,
  limit = START_LIMIT }) {
  await fs.rm(marker(folder), { force: true });
  try {
    await copy(file, incoming(exe), sha256).catch(error => {
      if (error instanceof InstallError) throw error;
      throw new InstallError('The new version could not be copied to ' + dirname(exe) + ' (' + error.code + ').');
    });
    let program;
    try {
      program = start(run, exe);
      await Promise.race([program.ended, seen(marker(folder), limit)]);
    } catch (error) {
      await program?.stop();
      throw new InstallError('The new version did not start: ' + error.message + '.');
    }
  } catch (error) {
    await dropIncoming(exe);
    throw error;
  }
}

// a folder cannot be renamed onto, so an old Mac app steps aside first and comes back if the new one does not fit
async function replace(from, exe) {
  if (!(await fs.stat(exe).catch(() => null))?.isDirectory()) return fs.rename(from, exe);
  // a new name each time: a leftover that another account may not delete must not block later updates
  // shortcut: a power loss between the two renames leaves only the renamed folders
  const old = exe + '.mynbt-old-' + Date.now();
  await fs.access(from);
  await fs.rename(exe, old);
  await fs.rename(from, exe).catch(async error => {
    await fs.rename(old, exe);
    throw error;
  });
  await fs.rm(old, { recursive: true, force: true }).catch(() => {});
}

// called by the new version: says that it runs, then takes the old one's lock and file as soon as they are free
async function takePlace({ exe, folder, takeLock, limit = UNLOCK_LIMIT }) {
  await fs.writeFile(marker(folder), '');
  await takeLock();
  for (let waited = 0; ; waited += PAUSE) {
    try {
      await replace(incoming(exe), exe);
      return;
    } catch (error) {
      if (error.code === 'ENOENT' || waited >= limit) {
        await dropIncoming(exe);
        throw new InstallError('The new version runs, but its file could not replace the old one (' + error.code +
          '). The next start opens the old version again.');
      }
    }
    await delay(PAUSE);
  }
}

module.exports = { REPLACES, checkWritable, dropIncoming, holds, startNew, takePlace };
