// SPDX-License-Identifier: GPL-3.0-only
// Apps Manager operations for Fault memory
const { pageCommands } = require('#nbt/page-commands');
const { PageRemote } = require('#nbt/page-remote');
const { loadPayload } = require('#nbt/page-payload');
const operations = require('#nbt/page-install');
const diagnostics = require('./diagnostics');
const paths = require('./paths');
const car = require('#nbt/car-setting');

const commands = pageCommands(paths);
for (const verb of ['cat', 'test -L', 'test -f']) commands.add(verb + " '" + paths.managedPath(car.FILE) + "'");

class FaultCodesRemote extends PageRemote {
  constructor(transport) {
    super(transport, paths, command => commands.has(command));
  }

  prepareSettings(settings) {
    return { car: car.prepare(settings) };
  }

  async writeSettings({ car: chosen } = {}) {
    if (chosen) await this.write(car.FILE, chosen);
  }

  async readChoices() {
    return { car: car.parse(await this.readSetting(car.FILE)) };
  }

  // runs once the new files are in place and before they are armed: the new library proves itself
  async resetProofs() {
    for (const name of paths.PROOFS) await this.remove(name);
  }
}

module.exports = {
  fileCount: paths.PAYLOAD.length,
  remote: transport => new FaultCodesRemote(transport),
  loadPayload: loadPayload.bind(null, paths),
  ...operations,
  settingsFields: [car.FIELD],
  dress: car.dress,
  ...diagnostics,
};
