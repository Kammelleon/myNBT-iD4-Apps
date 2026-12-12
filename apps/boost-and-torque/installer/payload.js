// SPDX-License-Identifier: GPL-3.0-only
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { dynamicSymbols } = require('#nbt/elf-symbols');
const { InstallError } = require('#nbt/errors');
const { FILES, HMI_LIBS, LIBRARY, READER, RUNTIME_LIBS } = require('./paths');

async function loadPayload(directory, install = false) {
  try {
    const library = await fs.readFile(join(directory, LIBRARY));
    const { imports, exports } = dynamicSymbols(library);
    const providers = new Map();
    const symbols = await fs.readFile(join(directory, 'symbols.txt'));
    if (symbols.some(byte => byte > 127)) throw new Error('symbols.txt must be ASCII');
    const lines = symbols.toString('ascii').split(/\r\n|[\n\r\v\f\x1c-\x1e]/);
    if (lines.at(-1) === '') lines.pop();
    for (const line of lines) {
      const words = line.trim().split(/\s+/);
      if (words.length !== 2) throw new Error('expected a provider and symbol: ' + line);
      const [provider, symbol] = words;
      if ((!HMI_LIBS.includes(provider) && !RUNTIME_LIBS.includes(provider)) || providers.has(symbol)) {
        throw new Error('invalid provider or duplicate symbol: ' + line);
      }
      providers.set(symbol, provider);
    }
    if (providers.size !== imports.size || [...providers.keys()].some(symbol => !imports.has(symbol)) ||
        !exports.has('pluginAppInfo')) {
      throw new Error('symbols.txt does not match the BoostAndTorque library');
    }

    const files = { [LIBRARY]: library };
    if (install) {
      for (const name of [...FILES, READER]) {
        if (name !== LIBRARY) files[name] = await fs.readFile(join(directory, name));
      }
      if (Object.values(files).some(data => data.length === 0)) throw new Error('empty plugin file');
    }
    return { providers, files };
  } catch (error) {
    throw new InstallError('Invalid payload in ' + directory + ': ' + error.message);
  }
}

module.exports = { loadPayload };
