// SPDX-License-Identifier: GPL-3.0-only
const { pageCommands } = require('#nbt/page-commands');
const paths = require('./paths');
const { READER_RUN, READER_SECONDS, RECORDS, SPEED, UNITS, managedPath, readerCommand } = paths;
const { DIDS } = require('./dids');

const commands = pageCommands(paths);
for (const verb of ['test -d', 'mkdir']) commands.add(verb + " '" + paths.STOP + "'");
for (const path of [managedPath(SPEED), managedPath(DIDS), ...RECORDS]) {
  commands.add("cat '" + path + "'");
}
for (const verb of ['cat', 'test -L', 'test -f']) commands.add(verb + " '" + managedPath(UNITS) + "'");
commands.add("rm -f '" + READER_RUN + "'");
commands.add(readerCommand());
for (const seconds of READER_SECONDS) commands.add(readerCommand(seconds));

module.exports = command => commands.has(command);
