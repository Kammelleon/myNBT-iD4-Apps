// SPDX-License-Identifier: GPL-3.0-only
const fs = require('node:fs/promises');
const { dirname, join } = require('node:path');

function consentStore(userData) {
  const file = join(userData, 'installer-consent.json');
  return {
    async read() {
      try {
        return JSON.parse(await fs.readFile(file, 'utf8'))?.accepted === true;
      } catch (error) {
        if (error.code === 'ENOENT' || error instanceof SyntaxError) return false;
        throw error;
      }
    },
    async accept() {
      await fs.mkdir(dirname(file), { recursive: true });
      const temporary = file + '.tmp';
      await fs.writeFile(temporary, '{"accepted":true}\n');
      await fs.rename(temporary, file);
    },
  };
}

module.exports = { consentStore };
