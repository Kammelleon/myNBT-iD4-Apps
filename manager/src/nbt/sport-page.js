// SPDX-License-Identifier: GPL-3.0-only
// files, payload checks and the scoped remote of an app with a Sport page and its own nbt_sport copy
const { InstallError } = require('./errors');
const { dynamicSymbols } = require('./elf-symbols');
const { pageCommands } = require('./page-commands');
const { install } = require('./page-install');
const { pagePaths } = require('./page-paths');
const { PageRemote } = require('./page-remote');
const { validateHelpers } = require('./qnx-program');

const READER = 'nbt_sport';
// an interrupted display trial matters only until the first sustained visit
const PROOFS = ['proven', 'proven.tmp', 'displayed', 'displayed.tmp', 'active', 'active.tmp'];

// prefix names the app's files in /fs/ram3, which its reader copy carries as strings
// programs: further programs of the app -> the strings each must contain
function sportPaths(name, prefix, { settings = [], obsolete = [], programs = {} } = {}) {
  const helpers = [READER, ...Object.keys(programs)];
  const page = pagePaths(name, '/fs/ram3/' + prefix + '-page.log', { programs: helpers, settings });
  page.OBSOLETE.push(...obsolete);
  page.MANAGED.push(...page.OBSOLETE);
  page.FLAGS.push('proven', 'active', 'displayed');
  page.MANAGED.push(...PROOFS);
  const PAYLOAD = [...page.FILES.filter(file => file !== page.MANIFEST), ...helpers, ...settings, page.MANIFEST];
  const LOGS = [page.LOG, '/fs/ram3/' + prefix + '-reader.log'];
  return { ...page, PAYLOAD, PROOFS, LOGS, PREFIX: prefix, READER, PROGRAMS: programs };
}

// validateIdentity refuses files of another app under this app's names
function validateSportPayload(paths, files, providers, validateIdentity) {
  if (Object.keys(files).length !== paths.PAYLOAD.length) throw new InstallError('Unexpected Sport payload files');
  for (const name of paths.PAYLOAD) {
    if (!Object.hasOwn(files, name) || !Buffer.isBuffer(files[name]) || !files[name].length) {
      throw new InstallError('Missing or empty Sport payload file: ' + name);
    }
  }
  const libraries = ['libc.so.3', 'libcpp.so.4', 'libm.so.2'];
  const helpers = { [READER]: { libraries, imports: ['dlsym', 'clock_gettime', 'fcntl'],
    marks: [paths.PREFIX + '-want\0', paths.PREFIX + '-did\0'] } };
  for (const [name, marks] of Object.entries(paths.PROGRAMS)) {
    helpers[name] = { libraries, imports: ['dlsym', 'clock_gettime'], marks };
  }
  validateHelpers(files, helpers);
  validateIdentity(files);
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
}

// validatePayload runs every app check before the first command
function sportRemote(paths, validatePayload) {
  const commands = pageCommands(paths);
  const clearActive = "rm -f '" + paths.managedPath('active') + "'";
  commands.delete(clearActive);
  for (const path of paths.LOGS) {
    for (const verb of ['cat', 'test -L', 'test -f']) commands.add(verb + " '" + path + "'");
  }

  return class SportRemote extends PageRemote {
    #installing = false;

    constructor(transport) {
      super(transport, paths, command => commands.has(command) || (this.#installing && command === clearActive));
    }

    async install(providers, files, log, progress) {
      validatePayload(files, providers);
      const snapshot = Object.fromEntries(paths.PAYLOAD.map(name => [name, Buffer.from(files[name])]));
      const imports = new Map(providers);
      this.#installing = true;
      try {
        await install(this, imports, snapshot, log, progress);
      } finally {
        this.#installing = false;
      }
    }

    // Runs once the new files are in place and before they are armed: the new library proves itself.
    async resetProofs() {
      for (const name of PROOFS) await this.remove(name);
    }

    async readLog(path = paths.LOG) {
      if (await this.exists(path, '-L') || !await this.exists(path, '-f')) return null;
      return super.readLog(path);
    }
  };
}

module.exports = { sportPaths, sportRemote, validateSportPayload, PROOFS };
