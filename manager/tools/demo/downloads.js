// SPDX-License-Identifier: GPL-3.0-only
// a pretend GitHub for the demo and the screenshots; nothing here opens a network connection
const { InstallError } = require('#nbt/errors');
const { RELEASES, settings, wait } = require('./state');

function demoDownloads() {
  const kept = new Set();

  async function list() {
    await wait(300);
    return { checked: new Date().toISOString(), problem: settings.internet === 'offline' ? 'no internet (demo)' : undefined,
      releases: RELEASES.map(release => ({ ...release, downloaded: kept.has(release.version) })) };
  }

  async function load(app, version, log, onProgress) {
    const pack = app.loadPackage(version);
    if (kept.has(version)) return pack;
    if (settings.internet === 'offline') throw new InstallError('Download failed: no internet (demo)');
    log('[demo] downloading ' + version + ', nothing is sent');
    for (let part = 1; part <= 10; part += 1) {
      await wait(120);
      onProgress(part / 10);
    }
    if (settings.internet === 'damaged') throw new InstallError('Download damaged: the checksum differs (demo).');
    kept.add(version);
    return pack;
  }

  return { list, load };
}

module.exports = { demoDownloads };
