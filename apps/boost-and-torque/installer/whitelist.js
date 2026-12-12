// SPDX-License-Identifier: GPL-3.0-only
const {
  DIRECTORY, EXECUTABLE, FRAMEWORK, LOG, MANAGED, READER_LOG, READER_RUN, READER_SECONDS,
  RECORDS, SPEED, WRITABLE, managedPath, readerCommand,
} = require('./paths');

const commands = new Set();
for (const verb of ['mkdir', 'chmod 0755', 'rmdir', 'test -L', 'test -e', 'test -d']) {
  commands.add(verb + " '" + DIRECTORY + "'");
}
for (const name of MANAGED) {
  for (const verb of ['rm -f', 'test -L', 'test -e', 'test -f']) {
    commands.add(verb + " '" + managedPath(name) + "'");
  }
}
for (const name of WRITABLE) {
  const path = managedPath(name);
  const temp = path + '.tmp';
  const mode = EXECUTABLE.includes(name) ? '0755' : '0644';
  commands.add("cat > '" + temp + "'");
  commands.add("cat '" + temp + "'");
  commands.add("chmod " + mode + " '" + temp + "' && mv '" + temp + "' '" + path + "'");
}
for (const path of [LOG, READER_LOG, managedPath(SPEED), ...RECORDS, ...Object.values(FRAMEWORK)]) {
  commands.add("cat '" + path + "'");
}
commands.add("rm -f '" + READER_RUN + "'");
commands.add(readerCommand());
for (const seconds of READER_SECONDS) commands.add(readerCommand(seconds));
for (const path of Object.values(FRAMEWORK)) commands.add("cksum '" + path + "'");

module.exports = command => commands.has(command);
