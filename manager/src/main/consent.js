// SPDX-License-Identifier: GPL-3.0-only
const fs = require('node:fs/promises');
const { dirname, join } = require('node:path');

// a new disclaimer text raises the version, so everyone accepts it again
const DISCLAIMER_VERSION = 2;
const DISCLAIMER_CHECKS = 4;

function consentStore(userData) {
  const file = join(userData, 'installer-consent.json');
  return {
    async read() {
      try {
        const saved = JSON.parse(await fs.readFile(file, 'utf8'));
        return saved?.accepted === true && saved.version === DISCLAIMER_VERSION;
      } catch (error) {
        if (error.code === 'ENOENT' || error instanceof SyntaxError) return false;
        throw error;
      }
    },
    async accept() {
      await fs.mkdir(dirname(file), { recursive: true });
      const temporary = file + '.tmp';
      await fs.writeFile(temporary, JSON.stringify({ accepted: true, version: DISCLAIMER_VERSION }) + '\n');
      await fs.rename(temporary, file);
    },
  };
}

module.exports = { DISCLAIMER_CHECKS, consentStore };
