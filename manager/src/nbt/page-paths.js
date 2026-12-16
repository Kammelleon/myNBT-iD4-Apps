// SPDX-License-Identifier: GPL-3.0-only
const { InstallError } = require('./errors');
const { LOGGER, logPaths } = require('./page-logs');

const HMI_LIBS = ['libAppFramework.A.so', 'libCoreFramework.A.so'];
const RUNTIME_LIBS = ['libcpp-ne.so.4', 'libc.so.3'];
const FRAMEWORK = Object.fromEntries(HMI_LIBS.map(name => [name, '/opt/hmi/lib/' + name]));

// logName is how the app's log files are called
function pagePaths(name, logName, { settings = [], programs: own = [], data = [], images = true } = {}) {
  const LOGS = logPaths(logName);
  const programs = [...own, LOGGER];
  const DIRECTORY = '/var/opt/hmi/data/rw/Plugins/' + name;
  const LIBRARY = 'lib' + name + '.so';
  const MANIFEST = name + '.manifest';
  const archive = name + '_ALL_Images.zip';
  const FILES = [LIBRARY, name + '.xml', name + '_ALL_Texts.zip', ...(images ? [archive] : []), MANIFEST];
  const OBSOLETE = images ? [] : [archive, archive + '.tmp'];
  const FLAGS = ['armed', 'attempt', 'disabled'];
  const WRITABLE = [...FILES, 'armed', ...settings, ...programs, ...data];
  const MANAGED = [...FILES, ...FLAGS, ...settings, ...programs, ...data];
  MANAGED.push(...MANAGED.map(file => file + '.tmp'), ...OBSOLETE);
  const EXECUTABLE = [LIBRARY, ...programs];
  const PAYLOAD = [...FILES, ...programs, ...data];

  function managedPath(name) {
    if (!MANAGED.includes(name)) throw new InstallError('Unknown page file: ' + name);
    return DIRECTORY + '/' + name;
  }

  return {
    NAME: name, LOG: LOGS.LOG, LOGS, DIRECTORY, EXECUTABLE, FILES, FLAGS, LIBRARY, MANAGED, MANIFEST,
    OBSOLETE, PAYLOAD, WRITABLE, managedPath, FRAMEWORK, HMI_LIBS, RUNTIME_LIBS,
  };
}

module.exports = { pagePaths, HMI_LIBS, RUNTIME_LIBS };
