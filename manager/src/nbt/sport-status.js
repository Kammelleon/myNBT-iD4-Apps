// SPDX-License-Identifier: GPL-3.0-only
// startup state, page and reader logs, staging, removal and the Manager entry of an app with a Sport page
const fs = require('node:fs/promises');
const { join, posix } = require('node:path');
const { InstallError } = require('./errors');
const { check } = require('./page-install');
const { sportRemote } = require('./sport-page');

function sportStatus(paths) {
  const { DIRECTORY, FLAGS, LIBRARY, LOGS, MANAGED, MANIFEST, NAME, managedPath } = paths;

  async function status(nbt, log = console.log) {
    const present = await nbt.directoryExists();
    const manifest = present && await nbt.exists(managedPath(MANIFEST), '-f');
    // the page's library without its manifest: an install or uninstall that was cut short, shown as Incomplete
    const installed = manifest || (present && await nbt.exists(managedPath(LIBRARY), '-f'));
    const flags = {};
    for (const name of FLAGS) {
      flags[name] = present && await nbt.exists(managedPath(name));
      log(name + ' = ' + (flags[name] ? 'present' : 'absent'));
    }
    if (!manifest) flags.armed = false;
    const data = await nbt.readLog();
    const lines = data?.toString('utf8').trimEnd().split(/\r?\n/) ?? [];
    log(lines.slice(-20).join('\n') || NAME + ' page log unavailable.');
    // as on the head unit, a display proof outweighs the attempt left next to it by a power cut
    const interrupted = flags.active && !flags.displayed;
    const proven = installed && flags.armed && flags.proven && !flags.disabled && !interrupted;
    return { installed, flags, proven };
  }

  async function saveLogs(nbt, output, log = console.log) {
    let saved = 0;
    for (const path of LOGS) {
      const data = await nbt.readLog(path);
      if (data === null) continue;
      if (!saved) await fs.mkdir(output, { recursive: true });
      const target = join(output, posix.basename(path));
      await fs.writeFile(target, data);
      log('Saved ' + target);
      ++saved;
    }
    if (!saved) throw new InstallError(NAME + ' logs unavailable');
  }

  async function uninstall(nbt, log = console.log) {
    if (await nbt.directoryExists()) {
      await nbt.validateFiles();
      await nbt.remove('armed');
      await nbt.remove(MANIFEST);
      for (const name of MANAGED) {
        if (name !== MANIFEST && name !== 'active' && name !== 'armed') await nbt.remove(name);
      }
      if (await nbt.exists(managedPath('active'))) log('Keeping the active marker until reinstall.');
      else await nbt.run("rmdir '" + DIRECTORY + "'");
    }
    log(NAME + ' is uninstalled.');
  }

  return { status, saveLogs, uninstall };
}

// copies the checked files and the local symbol map where the Apps Manager takes them from
async function stageSport(paths, loadPayload, source, target) {
  const { files } = await loadPayload(source, true);
  const symbols = await fs.readFile(join(source, 'symbols.txt'));
  await fs.mkdir(target, { recursive: true });
  for (const name of paths.OBSOLETE) await fs.rm(join(target, name), { force: true });
  for (const [name, data] of Object.entries(files)) await fs.writeFile(join(target, name), data);
  await fs.writeFile(join(target, 'symbols.txt'), symbols);
}

// what the Apps Manager calls for an app with a Sport page
function sportDescriptor(paths, loadPayload, validatePayload) {
  const SportRemote = sportRemote(paths, validatePayload);
  return {
    fileCount: paths.PAYLOAD.length,
    remote: transport => new SportRemote(transport),
    loadPayload,
    install: (nbt, ...args) => nbt.install(...args),
    check,
    ...sportStatus(paths),
  };
}

module.exports = { sportDescriptor, sportStatus, stageSport };
