// SPDX-License-Identifier: GPL-3.0-only
const { logCommands } = require('./page-logs');

function pageCommands({ DIRECTORY, EXECUTABLE, FRAMEWORK, LOGS, MANAGED, WRITABLE, managedPath }) {
  const commands = new Set();
  for (const verb of ['mkdir -p', 'chmod 0755', 'ls -a', 'rm -r', 'test -L', 'test -e', 'test -d']) {
    commands.add(verb + " '" + DIRECTORY + "'");
  }
  for (const name of MANAGED) {
    for (const verb of ['rm -f', 'test -L', 'test -e', 'test -f']) {
      commands.add(verb + " '" + managedPath(name) + "'");
    }
  }
  commands.add("touch '" + managedPath('attempt') + "'");
  for (const name of WRITABLE) {
    const path = managedPath(name);
    const temp = path + '.tmp';
    const mode = EXECUTABLE.includes(name) ? '0755' : '0644';
    commands.add("cat > '" + temp + "'");
    commands.add("cat '" + temp + "'");
    commands.add("chmod " + mode + " '" + temp + "' && mv '" + temp + "' '" + path + "'");
  }
  for (const command of logCommands(LOGS)) commands.add(command);
  for (const path of Object.values(FRAMEWORK)) {
    commands.add("cat '" + path + "'");
    commands.add("cksum '" + path + "'");
  }
  return commands;
}

module.exports = { pageCommands };
