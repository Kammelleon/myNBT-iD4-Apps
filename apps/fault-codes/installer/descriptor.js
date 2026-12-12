// SPDX-License-Identifier: GPL-3.0-only
// Apps Manager operations for Fault memory
const { pageCommands } = require('#nbt/page-commands');
const { PageRemote } = require('#nbt/page-remote');
const { loadPayload } = require('#nbt/page-payload');
const operations = require('#nbt/page-install');
const diagnostics = require('./diagnostics');
const paths = require('./paths');

const commands = pageCommands(paths);

module.exports = {
  fileCount: paths.PAYLOAD.length,
  remote: transport => new PageRemote(transport, paths, command => commands.has(command)),
  loadPayload: loadPayload.bind(null, paths),
  ...operations,
  ...diagnostics,
};
