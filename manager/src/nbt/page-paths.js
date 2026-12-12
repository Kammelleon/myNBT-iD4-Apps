// SPDX-License-Identifier: GPL-3.0-only
const { InstallError } = require('./errors');

const HMI_LIBS = ['libAppFramework.A.so', 'libCoreFramework.A.so'];
const RUNTIME_LIBS = ['libcpp-ne.so.4', 'libc.so.3'];
const FRAMEWORK = Object.fromEntries(HMI_LIBS.map(name => [name, '/opt/hmi/lib/' + name]));

function pagePaths(name, log, { settings = [], programs = [], data = [] } = {}) {
  const DIRECTORY = '/var/opt/hmi/data/rw/Plugins/' + name;
  const LIBRARY = 'lib' + name + '.so';
  const MANIFEST = name + '.manifest';
  const FILES = [LIBRARY, name + '.xml', name + '_ALL_Texts.zip', name + '_ALL_Images.zip', MANIFEST];
  const FLAGS = ['armed', 'attempt', 'disabled'];
  const WRITABLE = [...FILES, 'armed', ...settings, ...programs, ...data];
  const MANAGED = [...FILES, ...FLAGS, ...settings, ...programs, ...data];
  MANAGED.push(...MANAGED.map(file => file + '.tmp'));
  const EXECUTABLE = [LIBRARY, ...programs];
  const PAYLOAD = [...FILES, ...programs, ...data];

  function managedPath(name) {
    if (!MANAGED.includes(name)) throw new InstallError('Unknown page file: ' + name);
    return DIRECTORY + '/' + name;
  }

  return {
    NAME: name, LOG: log, DIRECTORY, EXECUTABLE, FILES, FLAGS, LIBRARY, MANAGED, MANIFEST,
    PAYLOAD, WRITABLE, managedPath, FRAMEWORK, HMI_LIBS, RUNTIME_LIBS,
  };
}

module.exports = { pagePaths, HMI_LIBS, RUNTIME_LIBS };
