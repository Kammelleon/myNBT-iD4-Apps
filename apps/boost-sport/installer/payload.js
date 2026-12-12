// SPDX-License-Identifier: GPL-3.0-only
// Sport scale settings and the native page payload
const { loadPayload: loadPage } = require('#nbt/page-payload');
const { dynamicSymbols } = require('#nbt/elf-symbols');
const { InstallError } = require('#nbt/errors');
const { validateHelpers } = require('./helpers');
const { validateIdentity } = require('./identity');
const paths = require('./paths');

const scales = /^rpm=[6789]000\r?\nnm=(?:500|600|640|700|750|800|900|1000)\r?\n$/;

function validateScales(files) {
  const data = files[paths.SCALES];
  if (!Buffer.isBuffer(data) || data.length > 19 || !scales.test(data.toString('latin1'))) {
    throw new InstallError('Invalid scales.cfg. Expected supported rpm and nm values, one per line.');
  }
}

function validatePayload(files, providers) {
  validateScales(files);
  if (Object.keys(files).length !== paths.PAYLOAD.length) throw new InstallError('Unexpected Sport payload files');
  for (const name of paths.PAYLOAD) {
    if (!Object.hasOwn(files, name) || !Buffer.isBuffer(files[name]) || !files[name].length) {
      throw new InstallError('Missing or empty Sport payload file: ' + name);
    }
  }
  validateHelpers(files);
  validateIdentity(files);
  const allowed = [...paths.HMI_LIBS, ...paths.RUNTIME_LIBS];
  try {
    const { imports, exports } = dynamicSymbols(files[paths.LIBRARY]);
    if (!exports.has('pluginAppInfo') || imports.size !== providers.size ||
        [...imports].some(name => !allowed.includes(providers.get(name)))) {
      throw new Error('plugin entry point or symbol map mismatch');
    }
  } catch (error) {
    throw new InstallError('Invalid ' + paths.LIBRARY + ': ' + error.message);
  }
}

async function loadPayload(directory, install = false) {
  const payload = await loadPage(paths, directory, install);
  if (install) validatePayload(payload.files, payload.providers);
  return payload;
}

module.exports = { loadPayload, validateScales, validatePayload };
