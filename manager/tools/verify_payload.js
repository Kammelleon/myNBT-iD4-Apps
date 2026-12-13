// SPDX-License-Identifier: GPL-3.0-only
// bind validated release payloads to the revision that produced them
const { execFileSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join, resolve } = require('node:path');
const { discoverApps } = require('#main/apps');

const root = resolve(__dirname, '../..');

function revision() {
  const git = (...args) => execFileSync('git', args, { cwd: root, encoding: 'utf8' }).trim();
  if (git('status', '--porcelain', '--untracked-files=all', '--', 'apps', 'platform')) {
    throw new Error('Uncommitted app or platform sources. Build release bundles from a clean revision.');
  }
  return git('rev-parse', 'HEAD');
}

function sameSources(built, commit) {
  try {
    const git = (...args) => execFileSync('git', args, { cwd: root, encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] });
    git('merge-base', '--is-ancestor', built, commit);
    return git('diff', '--name-only', built, commit, '--', 'apps/android-auto-and-carplay', 'platform',
      'core', ':!platform/sport-page', ':!platform/sport-reader').trim() === '';
  } catch {
    return false;
  }
}

async function digest(folder) {
  const hash = createHash('sha256');
  for (const name of (await fs.readdir(folder)).sort()) {
    const path = join(folder, name);
    const stat = await fs.lstat(path);
    if (!stat.isFile() && !stat.isDirectory()) throw new Error('Unexpected payload entry ' + path);
    const sum = stat.isDirectory() ? await digest(path) :
      createHash('sha256').update(await fs.readFile(path)).digest('hex');
    hash.update(JSON.stringify([name, stat.isDirectory(), sum]));
  }
  return hash.digest('hex');
}

async function validate(apps, folder, commit, local = false) {
  const bundles = {};
  for (const [id, app] of apps) {
    const key = app.payloadFolder ?? id;
    const directory = join(folder, key);
    const { providers } = await app.loadPayload(directory, true);
    if (key === 'phone') {
      // built from a clean commit whose phone sources are the same as now: later commits that change only the
      // Manager, the docs or other apps keep it current
      // +DIRTY marks a commit not on GitHub yet (or a changed tree): fine for a local test build, refused on CI
      const match = /-([0-9a-f]{8,40})\+(CLEAN|DIRTY)$/.exec(providers);
      if (match?.[2] === 'DIRTY' && (process.env.CI || !local)) {
        throw new Error('Phone payload must come from a commit on GitHub with a clean tree.');
      }
      if (!match || !(commit.startsWith(match[1]) || sameSources(match[1], commit))) {
        throw new Error('Phone payload is not built from the current phone sources. Rebuild it with --built.');
      }
    }
    bundles[key] = { revision: commit, sha256: await digest(directory) };
  }
  return bundles;
}

async function verify(record) {
  const folder = join(root, 'build', 'payload');
  const file = join(root, 'build', 'manager-bundles.json');
  const commit = revision();
  if (record && record !== commit) throw new Error('Source revision changed during staging.');
  const bundles = await validate(discoverApps(root), folder, commit, true);
  const data = JSON.stringify(bundles, null, 2);
  if (record) await fs.writeFile(file, data);
  else if (await fs.readFile(file, 'utf8') !== data) throw new Error('Stale payload. Run build_manager_payload.py.');
}

if (require.main === module) verify(process.argv[2]).catch(error => {
  console.error(error.message);
  process.exitCode = 1;
});

module.exports = { validate };
