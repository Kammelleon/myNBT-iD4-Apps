// SPDX-License-Identifier: GPL-3.0-only
const { InstallError } = require('#nbt/errors');
const { dynamicSymbols } = require('#nbt/elf-symbols');
const { removeLogs } = require('./page-logs');
const { HMI_LIBS } = require('./page-paths');

async function check(nbt, providers, log = console.log) {
  const required = [...providers].filter(([, provider]) => HMI_LIBS.includes(provider)).map(([symbol]) => symbol);
  const available = new Set();
  for (const name of HMI_LIBS) {
    const library = await nbt.frameworkLibrary(name);
    try {
      for (const symbol of dynamicSymbols(library).exports) available.add(symbol);
    } catch (error) {
      throw new InstallError('Invalid head unit framework library: ' + error.message);
    }
  }
  const missing = required.filter(symbol => !available.has(symbol));
  if (missing.length) throw new InstallError('Missing framework symbols: ' + missing.sort().join(', '));
  log('Framework check passed (' + required.length + ' imports).');
}

async function install(nbt, providers, files, log = console.log, progress = () => {}, settings = {}) {
  const { DIRECTORY, MANIFEST, NAME, OBSOLETE, PAYLOAD } = nbt.paths;
  // settings are checked before anything changes, so a typing error leaves the installed app as it was
  const prepared = nbt.prepareSettings ? nbt.prepareSettings(settings) : settings;
  progress('framework');
  await check(nbt, providers, log);
  progress('copy', 0);
  if (!await nbt.directoryExists()) await nbt.run("mkdir -p '" + DIRECTORY + "'");
  await nbt.validateFiles();
  // armed goes first and the manifest comes back last: a copy cut short leaves a folder that iDrive does not load
  // and that the Manager shows as Incomplete, with Reinstall and Uninstall
  await nbt.remove('armed');
  await nbt.remove(MANIFEST);
  for (const name of OBSOLETE) await nbt.remove(name);
  await nbt.run("chmod 0755 '" + DIRECTORY + "'");
  let copied = 0;
  for (const name of [...PAYLOAD.filter(name => name !== MANIFEST), MANIFEST]) {
    await nbt.write(name, files[name]);
    progress('copy', ++copied);
  }
  progress('guard');
  await nbt.clearRuntime?.({ check: false });
  await nbt.resetProofs?.();
  for (const name of ['disabled', 'attempt', 'disabled.tmp', 'attempt.tmp']) await nbt.remove(name);
  await nbt.resetSettings?.();
  await nbt.writeSettings?.(prepared);
  await nbt.write('armed', Buffer.from('1\n'));
  log(NAME + ' installed and armed.');
}

async function uninstall(nbt, log = console.log) {
  const { DIRECTORY, MANIFEST, NAME, MANAGED } = nbt.paths;
  if (await nbt.directoryExists()) {
    await nbt.validateFiles();
    await nbt.remove('armed');
    await nbt.remove(MANIFEST);
    for (const name of MANAGED) if (name !== MANIFEST && name !== 'armed') await nbt.remove(name);
    await nbt.clearRuntime?.();
    await nbt.removeDirectory();
  }
  await removeLogs(nbt);
  log(NAME + ' is uninstalled.');
}

module.exports = { check, install, uninstall };
