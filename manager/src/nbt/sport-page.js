// SPDX-License-Identifier: GPL-3.0-only
// files, payload checks and the scoped remote of an app with a Sport page and optional diagnostic reader
const { STYLE, parseStyle, prepareStyle } = require('./style-choice');
const { InstallError } = require('./errors');
const { dynamicSymbols } = require('./elf-symbols');
const { detectedTables } = require('./identify');
const { pageCommands } = require('./page-commands');
const { install } = require('./page-install');
const { LOGGER } = require('./page-logs');
const { pagePaths } = require('./page-paths');
const { PageRemote } = require('./page-remote');
const { validateHelpers } = require('./qnx-program');
const { CHANNELS, TABLES } = require('./sport-channels');
const { UNITS, prepareUnits, parseUnits } = require('./units-setting');

const READER = 'nbt_sport';
// an interrupted display trial matters only until the first sustained visit
const PROOFS = ['proven', 'displayed', 'active'].flatMap(name => [name, name + '.tmp']);

// prefix names the app's files in /fs/ram3
// channels: the app reads a channels file written from the chosen control unit tables
// programs: further programs of the app -> the strings each must contain
function sportPaths(name, prefix, options = {}) {
  const { settings = [], obsolete = [], reader = true, channels = false, programs = {} } = options;
  const helpers = Object.keys(programs);
  if (reader) helpers.unshift(READER);
  const page = pagePaths(name, prefix, { programs: helpers, settings });
  if (!reader) {
    for (const file of [READER, CHANNELS, TABLES]) page.OBSOLETE.push(file, file + '.tmp');
  } else if (channels) {
    page.WRITABLE.push(CHANNELS, TABLES);
    page.MANAGED.push(CHANNELS, CHANNELS + '.tmp', TABLES, TABLES + '.tmp');
  }
  page.WRITABLE.push(UNITS, STYLE);
  page.MANAGED.push(UNITS, UNITS + '.tmp', STYLE, STYLE + '.tmp');
  page.OBSOLETE.push(...obsolete);
  page.MANAGED.push(...page.OBSOLETE);
  page.FLAGS.push('proven', 'active', 'displayed');
  page.MANAGED.push(...PROOFS);
  const PAYLOAD = [...page.FILES.filter(file => file !== page.MANIFEST), ...helpers, LOGGER, ...settings, page.MANIFEST];
  return { ...page, PAYLOAD, PROOFS, PREFIX: prefix, READER: reader ? READER : null, PROGRAMS: programs };
}

// validateIdentity refuses files of another app under this app's names and tells which look they are
function validateSportPayload(paths, files, providers, validateIdentity) {
  if (Object.keys(files).length !== paths.PAYLOAD.length) throw new InstallError('Unexpected Sport payload files');
  for (const name of paths.PAYLOAD) {
    if (!Object.hasOwn(files, name) || !Buffer.isBuffer(files[name]) || !files[name].length) {
      throw new InstallError('Missing or empty Sport payload file: ' + name);
    }
  }
  const libraries = ['libc.so.3', 'libcpp.so.4', 'libm.so.2'];
  const helpers = {
    [LOGGER]: { libraries: ['libc.so.3'], imports: ['shm_open', 'statvfs'], marks: ['session-%d%s.log\0'] },
  };
  if (paths.READER) {
    helpers[READER] = { libraries, imports: ['dlsym', 'clock_gettime', 'fcntl'],
      marks: [paths.PREFIX + '-want\0', paths.PREFIX + '-did\0'] };
  }
  for (const [name, marks] of Object.entries(paths.PROGRAMS)) {
    helpers[name] = { libraries, imports: ['dlsym', 'clock_gettime'], marks };
  }
  validateHelpers(files, helpers);
  const style = validateIdentity(files);
  const allowed = [...paths.HMI_LIBS, ...paths.RUNTIME_LIBS];
  try {
    const { imports, exports } = dynamicSymbols(files[paths.LIBRARY]);
    if (!exports.has('pluginAppInfo') || imports.size !== providers.size ||
        [...imports].some(name => !allowed.includes(providers.get(name)))) {
      throw new Error('plugin entry point or symbol map mismatch');
    }
  } catch (error) {
    throw new InstallError('Invalid ' + paths.LIBRARY + ': ' + error.message);
  }
  return style;
}

// validatePayload runs every app check before the first command
// channels: the app's sportChannels, or null
function sportRemote(paths, validatePayload, channels = null) {
  const commands = pageCommands(paths);
  const clearActive = "rm -f '" + paths.managedPath('active') + "'";
  commands.delete(clearActive);
  const settings = channels ? [CHANNELS, TABLES, UNITS, STYLE] : [UNITS, STYLE];
  for (const path of settings.map(paths.managedPath)) {
    for (const verb of ['cat', 'test -L', 'test -f']) commands.add(verb + " '" + path + "'");
  }

  return class SportRemote extends PageRemote {
    #installing = false;

    constructor(transport) {
      super(transport, paths, command => commands.has(command) || (this.#installing && command === clearActive));
    }

    async install(providers, files, log, progress, settings) {
      validatePayload(files, providers);
      const snapshot = Object.fromEntries(paths.PAYLOAD.map(name => [name, Buffer.from(files[name])]));
      const imports = new Map(providers);
      this.#installing = true;
      try {
        await install(this, imports, snapshot, log, progress, settings);
      } finally {
        this.#installing = false;
      }
    }

    prepareSettings(settings) {
      return { ...channels?.prepareFiles(settings), units: prepareUnits(settings), style: prepareStyle(settings) };
    }

    // no channels file keeps the reader's and the page's built-in table; no units choice keeps the NBT's own
    async writeSettings(prepared) {
      if (prepared?.units) await this.write(UNITS, prepared.units);
      if (prepared?.style) await this.write(STYLE, prepared.style);
      else await this.remove(STYLE);
      if (!channels) return;
      // different tables can give identical channels, even when a reinstall stops between the two writes
      await this.remove(TABLES);
      if (prepared?.channels) await this.write(CHANNELS, prepared.channels);
      else await this.remove(CHANNELS);
      if (prepared?.tables) await this.write(TABLES, prepared.tables);
    }

    // what OPTION > Settings > Units or the last install left on the NBT
    async readUnits() {
      return parseUnits(await this.readSetting(UNITS));
    }

    async readStyle() {
      return parseStyle(await this.readSetting(STYLE));
    }

    // Runs once the new files are in place and before they are armed: the new library proves itself.
    async resetProofs() {
      for (const name of PROOFS) await this.remove(name);
    }

    // the tables of the installed channels file; null when it is one no choice gives
    async readChannels() {
      const data = await this.readSetting(CHANNELS);
      const tables = data && await this.readSetting(TABLES);
      return channels.match(data?.toString('latin1'), tables?.toString('latin1'), detectedTables(this.transport));
    }
  };
}

module.exports = { sportPaths, sportRemote, validateSportPayload, PROOFS };
