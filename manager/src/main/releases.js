// SPDX-License-Identifier: GPL-3.0-only
// list, download and keep the release packages an app's own project publishes on GitHub
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { InstallError } = require('#nbt/errors');

const SHOWN = 10;
const KEPT = 5;
const LARGEST = 32 * 1024 * 1024;
const LIST_TIMEOUT = 15000;
const IDLE_TIMEOUT = 30000;
// the version becomes a file name on this PC, so nothing else is accepted
const TAG = /^v(\d{4}\.\d{2}\.\d{2}(?:\.\d+)*(?:-[0-9a-f]{7,40})?)$/;

function readRelease(release, { repository, asset }) {
  const version = TAG.exec(release?.tag_name ?? '')?.[1];
  const file = Array.isArray(release?.assets) ? release.assets.find(({ name }) => name?.endsWith(asset)) : undefined;
  const sha256 = /^sha256:([0-9a-f]{64})$/.exec(file?.digest ?? '')?.[1];
  const url = String(file?.browser_download_url);
  if (release?.draft || !version || !sha256 || !(file.size > 0 && file.size <= LARGEST) ||
      !url.startsWith(`https://github.com/${repository}/releases/download/`)) return null;
  return { version, sha256, url, size: file.size, published: String(release.published_at),
    notes: String(release.body ?? '').slice(0, 20000) };
}

const sum = bytes => createHash('sha256').update(bytes).digest('hex');

async function writeWhole(path, data) {
  await fs.writeFile(path + '.tmp', data);
  await fs.rename(path + '.tmp', path);
}

function releaseStore({ folder, fetch }) {
  const place = id => join(folder, id);
  const listFile = id => join(place(id), 'releases.json');
  const packageFile = (id, version) => join(place(id), version + '.zip');

  async function saved(id) {
    try {
      const list = JSON.parse(await fs.readFile(listFile(id), 'utf8'));
      if (Array.isArray(list?.releases)) return list;
    } catch (error) {
      if (error.code !== 'ENOENT' && !(error instanceof SyntaxError)) throw error;
    }
    return { checked: null, releases: [] };
  }

  async function ask({ id, releases: source }) {
    const response = await fetch(`https://api.github.com/repos/${source.repository}/releases?per_page=30`, {
      headers: { accept: 'application/vnd.github+json' }, signal: AbortSignal.timeout(LIST_TIMEOUT) });
    if (!response.ok) throw new Error('GitHub answered ' + response.status);
    const found = (await response.json()).map(release => readRelease(release, source)).filter(Boolean)
      .sort((a, b) => a.published < b.published ? 1 : -1);
    if (!found.length) throw new Error('no usable release found');
    const shown = found.slice(0, SHOWN);
    // a version kept on this PC stays in the list, so it can still be installed without the internet
    for (const release of [...found.slice(SHOWN), ...(await saved(id)).releases]) {
      if (!shown.some(({ version }) => version === release.version) && await present({ id }, release)) shown.push(release);
    }
    const list = { checked: new Date().toISOString(), releases: shown };
    await fs.mkdir(place(id), { recursive: true });
    await writeWhole(listFile(id), JSON.stringify(list));
    return list;
  }

  async function present({ id }, { version, sha256 }) {
    try {
      const bytes = await fs.readFile(packageFile(id, version));
      return sum(bytes) === sha256 ? bytes : null;
    } catch (error) {
      if (error.code === 'ENOENT') return null;
      throw error;
    }
  }

  // without the internet the last list stays in use, with what was downloaded before
  async function list(app, refresh = false) {
    let current;
    let problem;
    try {
      current = refresh ? await ask(app) : await saved(app.id);
    } catch (error) {
      problem = error.message;
      current = await saved(app.id);
    }
    const releases = await Promise.all(current.releases.map(async release => ({ version: release.version,
      published: release.published, notes: release.notes, size: release.size,
      downloaded: Boolean(await present(app, release)) })));
    return { checked: current.checked, problem, releases };
  }

  async function prune(id) {
    const names = (await fs.readdir(place(id))).filter(name => name.endsWith('.zip'));
    const aged = await Promise.all(names.map(async name => [name, (await fs.stat(join(place(id), name))).mtimeMs]));
    for (const [name] of aged.sort((a, b) => b[1] - a[1]).slice(KEPT)) await fs.rm(join(place(id), name), { force: true });
  }

  async function receive({ url, size }, onProgress) {
    const stop = new AbortController();
    let timer;
    const wait = () => {
      clearTimeout(timer);
      timer = setTimeout(() => stop.abort(new Error('no data for 30 seconds')), IDLE_TIMEOUT);
    };
    try {
      wait();
      const response = await fetch(url, { signal: stop.signal });
      if (!response.ok) throw new Error('GitHub answered ' + response.status);
      const chunks = [];
      let received = 0;
      for await (const chunk of response.body) {
        wait();
        received += chunk.length;
        if (received > size) throw new Error('larger than announced');
        chunks.push(chunk);
        onProgress(received / size);
      }
      return Buffer.concat(chunks);
    } catch (error) {
      throw stop.signal.aborted ? stop.signal.reason : error;
    } finally {
      clearTimeout(timer);
    }
  }

  function open(app, version, bytes) {
    const pack = app.loadPackage(bytes);
    if (pack.providers.replace(/\+(CLEAN|DIRTY)$/, '') !== version) {
      throw new InstallError(`Invalid package: ${version} was asked for, this is ${pack.providers}.`);
    }
    return pack;
  }

  // the package of that version, read and checked; only a usable one is kept
  async function load(app, version, log = () => {}, onProgress = () => {}) {
    const release = (await saved(app.id)).releases.find(entry => entry.version === version);
    if (!release) throw new InstallError('That version is no longer listed. Check for new versions again.');
    const kept = await present(app, release);
    if (kept) return open(app, version, kept);
    log(`Downloading ${version} from github.com/${app.releases.repository} ...`);
    let bytes;
    try {
      bytes = await receive(release, onProgress);
    } catch (error) {
      throw new InstallError('Download failed: ' + error.message);
    }
    if (sum(bytes) !== release.sha256) throw new InstallError('Download damaged: the checksum differs from GitHub\'s.');
    const pack = open(app, version, bytes);
    await writeWhole(packageFile(app.id, version), bytes);
    await prune(app.id);
    log('Downloaded, the checksum matches GitHub\'s.');
    return pack;
  }

  return { list, load };
}

module.exports = { releaseStore };
