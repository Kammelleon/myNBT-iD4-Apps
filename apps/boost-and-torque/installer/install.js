// SPDX-License-Identifier: GPL-3.0-only
const { InstallError } = require('#nbt/errors');
const { dynamicSymbols } = require('#nbt/elf-symbols');
const { DIRECTORY, FILES, FLAGS, HMI_LIBS, MANIFEST, READER, READER_RUN, SPEED } = require('./paths');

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

async function install(nbt, providers, files, log = console.log, progress = () => {}) {
  progress('framework');
  await check(nbt, providers, log);
  progress('copy', 0);
  if (!await nbt.directoryExists()) await nbt.run("mkdir '" + DIRECTORY + "'");
  await nbt.validateFiles();
  await nbt.remove(MANIFEST);
  await nbt.remove('armed');
  await nbt.run("chmod 0755 '" + DIRECTORY + "'");
  let copied = 0;
  for (const name of [...FILES, READER]) {
    await nbt.write(name, files[name]);
    progress('copy', ++copied);
  }
  progress('guard');
  await nbt.run("rm -f '" + READER_RUN + "'", { check: false });
  for (const name of ['disabled', 'attempt', 'disabled.tmp', 'attempt.tmp']) await nbt.remove(name);
  // without a speed file the page and the reader use the normal refresh rate
  for (const name of [SPEED, SPEED + '.tmp']) await nbt.remove(name);
  await nbt.write('armed', Buffer.from('1\n'));
  log('BoostAndTorque installed and armed.');
  progress('restart');
}

async function uninstall(nbt, log = console.log) {
  if (await nbt.directoryExists()) {
    await nbt.validateFiles();
    await nbt.remove(MANIFEST);
    for (const name of [...FILES.slice(0, -1), ...FLAGS, SPEED, READER]) await nbt.remove(name);
    for (const name of [...FILES, ...FLAGS, SPEED, READER]) await nbt.remove(name + '.tmp');
    await nbt.run("rm -f '" + READER_RUN + "'");
    await nbt.run("rmdir '" + DIRECTORY + "'");
  }
  log('BoostAndTorque is uninstalled.');
}

module.exports = { check, install, uninstall };
