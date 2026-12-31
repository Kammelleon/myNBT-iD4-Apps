// SPDX-License-Identifier: GPL-3.0-only
// find a newer Manager on GitHub, download it and hand over to it
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { InstallError } = require('#nbt/errors');
const { askGitHub, receive, releaseFile } = require('./github');
const swap = require('./manager-swap');
const { portable } = require('./own-install');

const REPOSITORY = 'Kammelleon/myNBT-iD4-Apps';
const RELEASES_PAGE = `https://github.com/${REPOSITORY}/releases`;
const LARGEST = 300 * 1024 * 1024;
const TAG = /^v(\d+\.\d+\.\d+)$/;
const STAGED = /^(\d+\.\d+\.\d+)\.(exe|AppImage|dmg|app)$/;

function newer(version, than) {
  const [a, b] = [version, than].map(text => text.split('.').map(part => parseInt(part, 10)));
  const index = [0, 1, 2].find(place => a[place] !== b[place]);
  return index !== undefined && a[index] > b[index];
}

function readManager(release, current, asset) {
  const version = TAG.exec(release?.tag_name ?? '')?.[1];
  const file = releaseFile(release, REPOSITORY, name => asset.test(name), LARGEST);
  if (release?.draft || release?.prerelease || !version || !file || !newer(version, current)) return null;
  return { version, ...file, notes: String(release.body ?? '').slice(0, 20000) };
}

// writes the release's file to path; what does not match GitHub's size and checksum is deleted
async function fetchWhole(fetch, release, path, onProgress) {
  const part = path + '.part';
  const hash = createHash('sha256');
  const file = await fs.open(part, 'w');
  try {
    await receive(fetch, release, async (chunk, done) => {
      hash.update(chunk);
      await file.writeFile(chunk);
      onProgress(done);
    }).catch(error => {
      throw new InstallError('The download failed: ' + error.message + '.');
    }).finally(() => file.close());
    if (hash.digest('hex') !== release.sha256) {
      throw new InstallError('The download arrived damaged: its checksum differs from GitHub\'s.');
    }
    await fs.rename(part, path);
  } catch (error) {
    await fs.rm(part, { force: true });
    throw error;
  }
}

// kind: see own-install.js; exe: the Manager's file on this PC.
// replaces: this program is a new version that still has to take that place
// takeLock: waits for the lock that keeps a second Manager from starting
class ManagerUpdater {
  #found = null;
  #finished;
  #downloading;

  constructor({ version, exe, kind = portable(exe), replaces = false, folder, fetch, takeLock, start, limit }) {
    Object.assign(this, { version, exe, kind, replaces, folder, fetch, takeLock, start, limit });
  }

  #staged() {
    return join(this.folder, this.#found.version + this.kind.ext);
  }

  #isReady() {
    return swap.holds(this.#staged(), this.#found.sha256);
  }

  // keeps only a finished download of a later version; the one this program runs from stays locked until the next start
  async #tidy() {
    for (const name of await fs.readdir(this.folder).catch(() => [])) {
      const version = STAGED.exec(name)?.[1];
      // a new Mac version runs from its unpacked app until the next start
      if (this.replaces && name === this.version + '.app') continue;
      if (name.endsWith('.part') || version && !newer(version, this.version)) {
        await fs.rm(join(this.folder, name), { recursive: true, force: true }).catch(() => {});
      }
    }
  }

  // true when this program has replaced an older Manager; a reloaded window gets the same answer
  finish() {
    this.#finished ??= this.#arrive();
    return this.#finished;
  }

  async #arrive() {
    const { exe, folder, takeLock, limit } = this;
    if (this.replaces) await swap.takePlace({ exe, folder, takeLock, limit });
    else await swap.dropIncoming(exe);
    await this.#tidy();
    return this.replaces;
  }

  async check() {
    this.#found = readManager(await askGitHub(this.fetch, REPOSITORY + '/releases/latest'), this.version,
      this.kind.asset);
    if (!this.#found) return null;
    const { version, notes } = this.#found;
    if (this.kind.manual) return { version, notes, ready: false, manual: true };
    return { version, notes, ready: await this.#isReady() };
  }

  // a reloaded window may ask again while the first download still runs
  download(onProgress) {
    this.#downloading ??= this.#download(onProgress).finally(() => { this.#downloading = undefined; });
    return this.#downloading;
  }

  async #download(onProgress) {
    if (!this.#found) throw new InstallError('No newer version is known.');
    if (await this.#isReady()) return;
    await swap.checkWritable(this.exe);
    await fs.mkdir(this.folder, { recursive: true });
    await fetchWhole(this.fetch, this.#found, this.#staged(), onProgress);
  }

  // resolves once the new version runs, so this program can close
  async restart() {
    if (!this.#found) throw new InstallError('No newer version is known.');
    const file = this.#staged();
    if (!await this.#isReady()) {
      await fs.rm(file, { force: true });
      throw new InstallError('The downloaded file is missing or damaged. Download it again.');
    }
    const { exe, folder, kind, start, limit } = this;
    const { source, program } = await kind.prepare(file, folder, this.#found.version).catch(error => {
      throw new InstallError('The new version could not be unpacked: ' + error.message);
    });
    await swap.startNew({ exe, file: source, program, sha256: this.#found.sha256, folder, copy: kind.copy, start, limit });
  }
}

module.exports = { RELEASES_PAGE, ManagerUpdater };
