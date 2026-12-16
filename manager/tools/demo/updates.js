// SPDX-License-Identifier: GPL-3.0-only
// a pretend newer Apps Manager for the demo and the screenshots; nothing is downloaded or replaced
const { InstallError } = require('#nbt/errors');
const { settings, wait } = require('./state');

const OFFER = { version: '9.9.9',
  notes: '**New**\n\n- Demo notes of the next version.\n\n**Fixes**\n\n- A fix.\n- Another fix.' };

function demoUpdates() {
  let ready = false;
  return {
    finish: async () => settings.manager === 'updated',
    async check() {
      await wait(300);
      if (settings.internet === 'offline') throw new Error('no internet (demo)');
      return ['offered', 'refused'].includes(settings.manager) ? { ...OFFER, ready } : null;
    },
    async download(onProgress) {
      for (let part = 1; part <= 20; part += 1) {
        await wait(200);
        onProgress(part / 20);
        if (settings.internet === 'damaged' && part === 12) {
          throw new InstallError('The download arrived damaged (demo).');
        }
      }
      ready = true;
    },
    async restart() {
      await wait(1500);
      throw new InstallError(settings.manager === 'refused' ? 'The new version did not start: it closed again (demo).' :
        'This is the demo, so nothing is replaced.');
    },
  };
}

module.exports = { demoUpdates };
