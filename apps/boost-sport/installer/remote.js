// SPDX-License-Identifier: GPL-3.0-only
// restrict Sport operations to its page files and read-only logs
const { pageCommands } = require('#nbt/page-commands');
const { PageRemote } = require('#nbt/page-remote');
const { install } = require('#nbt/page-install');
const { validatePayload } = require('./payload');
const paths = require('./paths');
const { LOGS, managedPath } = paths;

const commands = pageCommands(paths);
const clearActive = "rm -f '" + managedPath('active') + "'";
commands.delete(clearActive);
for (const path of LOGS) {
  for (const verb of ['cat', 'test -L', 'test -f']) commands.add(verb + " '" + path + "'");
}

class SportRemote extends PageRemote {
  #clearActive = false;

  constructor(transport) {
    super(transport, paths, command => commands.has(command) || (this.#clearActive && command === clearActive));
  }

  async install(providers, files, log, progress) {
    validatePayload(files, providers);
    const snapshot = Object.fromEntries(paths.PAYLOAD.map(name => [name, Buffer.from(files[name])]));
    const imports = new Map(providers);
    const present = await this.directoryExists();
    const reset = present && await this.exists(managedPath('active'));
    // the new library has to prove its own start and first display
    if (present) for (const name of ['proven', 'proven.tmp', 'displayed', 'displayed.tmp']) await this.remove(name);
    await install(this, imports, snapshot, log, progress);
    if (!reset) return;
    this.#clearActive = true;
    try {
      await this.remove('active');
    } finally {
      this.#clearActive = false;
    }
  }

  async readLog(path = paths.LOG) {
    if (await this.exists(path, '-L') || !await this.exists(path, '-f')) return null;
    return super.readLog(path);
  }
}

module.exports = { SportRemote };
