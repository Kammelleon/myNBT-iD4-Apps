// SPDX-License-Identifier: GPL-3.0-only
// bind validated release payloads to the revision that produced them
const { execFileSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join, resolve } = require('node:path');
const { discoverApps } = require('#main/apps');
const { FILE: DATES, fromGit } = require('#main/app-dates');

const root = resolve(__dirname, '../..');

function revision() {
  const git = (...args) => execFileSync('git', args, { cwd: root, encoding: 'utf8' }).trim();
  if (git('status', '--porcelain', '--untracked-files=all', '--', 'apps', 'platform')) {
    throw new Error('Uncommitted app or platform sources. Build release bundles from a clean revision.');
  }
  return git('rev-parse', 'HEAD');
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

async function validate(apps, folder, commit) {
  const bundles = {};
  for (const [id, app] of apps) {
    // an app installed from its project's releases has nothing in this build
    if (app.releases) continue;
    const directory = join(folder, id);
    await app.loadPayload(directory, true);
    bundles[id] = { revision: commit, sha256: await digest(directory) };
  }
  return bundles;
}

async function verify(record) {
  const folder = join(root, 'build', 'payload');
  const file = join(root, 'build', 'manager-bundles.json');
  const commit = revision();
  if (record && record !== commit) throw new Error('Source revision changed during staging.');
  const bundles = await validate(discoverApps(root), folder, commit);
  const data = JSON.stringify(bundles, null, 2);
  if (record) await fs.writeFile(file, data);
  else if (await fs.readFile(file, 'utf8') !== data) throw new Error('Stale payload. Run build_manager_payload.py.');
  // the packaged exe has no git: it reads the apps' dates from this file
  const apps = discoverApps(root);
  await fs.writeFile(join(root, DATES), JSON.stringify(fromGit(root, [...apps.keys()]), null, 2));
}

if (require.main === module) verify(process.argv[2]).catch(error => {
  console.error(error.message);
  process.exitCode = 1;
});

module.exports = { validate };
