// SPDX-License-Identifier: GPL-3.0-only
const { InstallError } = require('#nbt/errors');

const DIRECTORY = '/var/opt/hmi/data/rw/Plugins/BoostAndTorque';
const LIBRARY = 'libBoostAndTorque.so';
const MANIFEST = 'BoostAndTorque.manifest';
const FILES = [LIBRARY, 'BoostAndTorque.xml', 'BoostAndTorque_ALL_Texts.zip', 'BoostAndTorque_ALL_Images.zip', MANIFEST];
const FLAGS = ['armed', 'attempt', 'disabled'];
const SPEED = 'speed';
const READER = 'nbt_boost';
const WRITABLE = [...FILES, 'armed', SPEED, READER];
const MANAGED = [...FILES, ...FLAGS, SPEED, READER];
MANAGED.push(...MANAGED.map(name => name + '.tmp'));
const EXECUTABLE = [LIBRARY, READER];
const LOG = '/fs/ram3/nbt-boost-and-torque.log';
const READER_LOG = '/fs/ram3/nbt-aa-boost.log';
const READER_RUN = '/fs/ram3/nbt_boost';
const READER_SECONDS = [60, 120, 300, 600];
const RECORDS = ['/fs/ram3/nbt-aa-torque', '/fs/ram3/nbt-aa-boost-v2', '/fs/ram3/nbt-boost-and-torque-want'];
const HMI_LIBS = ['libAppFramework.A.so', 'libCoreFramework.A.so'];
const RUNTIME_LIBS = ['libcpp-ne.so.4', 'libc.so.3'];
const FRAMEWORK = Object.fromEntries(HMI_LIBS.map(name => [name, '/opt/hmi/lib/' + name]));

function managedPath(name) {
  if (!MANAGED.includes(name)) throw new InstallError('Unknown page file: ' + name);
  return DIRECTORY + '/' + name;
}

function readerCommand(seconds) {
  const args = seconds == null ? '--once --verbose' : '--seconds ' + seconds;
  return "cp '" + managedPath(READER) + "' '" + READER_RUN + "' && chmod 700 '" + READER_RUN +
    "' && LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib '" + READER_RUN + "' " + args + ' 2>&1';
}

module.exports = {
  DIRECTORY, EXECUTABLE, FILES, FLAGS, FRAMEWORK, HMI_LIBS, LIBRARY, LOG, MANAGED, MANIFEST,
  READER, READER_LOG, READER_RUN, READER_SECONDS, RECORDS, RUNTIME_LIBS, SPEED, WRITABLE, managedPath, readerCommand,
};
