// SPDX-License-Identifier: GPL-3.0-only
// restrict Sport operations to its page files and read-only logs
const { pageCommands } = require('#nbt/page-commands');
const { PageRemote } = require('#nbt/page-remote');
const { install } = require('#nbt/page-install');
const { validatePayload } = require('./payload');
const paths = require('./paths');
const { LOGS, PROOFS, managedPath } = paths;

const commands = pageCommands(paths);
const clearActive = "rm -f '" + managedPath('active') + "'";
commands.delete(clearActive);
for (const path of LOGS) {
  for (const verb of ['cat', 'test -L', 'test -f']) commands.add(verb + " '" + path + "'");
}

class SportRemote extends PageRemote {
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
}

module.exports = { SportRemote };
