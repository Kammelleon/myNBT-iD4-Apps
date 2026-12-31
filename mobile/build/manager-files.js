// SPDX-License-Identifier: GPL-3.0-only
// copies the files that the Windows build packs into the folder that the phone's Node starts from
const fs = require('node:fs/promises');
const { dirname, join, resolve } = require('node:path');
const { fromGit } = require('#main/app-dates');
const { patched } = require('./ssh2-patch');
const { WORDS, reword } = require('./wording');

const ROOT = resolve(__dirname, '../..');
const PAGE_ONLY = /^(docs\/images|manager\/src\/renderer|manager\/assets)\//;
const START = 'mobile/node/main.js';

async function packed() {
  const { build } = JSON.parse(await fs.readFile(join(ROOT, 'package.json'), 'utf8'));
  const files = new Set();
  for (const pattern of build.files) {
    for await (const file of fs.glob(pattern, { cwd: ROOT })) {
      if ((await fs.stat(join(ROOT, file))).isFile()) files.add(file);
    }
  }
  return [...files].sort();
}

async function copy(file, target) {
  await fs.mkdir(dirname(join(target, file)), { recursive: true });
  await fs.copyFile(join(ROOT, file), join(target, file));
}

// the phone starts another file than Windows and has no use for the build settings
async function writePackage(target) {
  const { name, version, license, author, imports, dependencies } =
    JSON.parse(await fs.readFile(join(ROOT, 'package.json'), 'utf8'));
  await fs.writeFile(join(target, 'package.json'),
    JSON.stringify({ name, version, private: true, license, author, main: START, imports, dependencies },
      null, 2) + '\n');
}

async function copyModule(name, target, seen = new Set()) {
  if (seen.has(name)) return;
  seen.add(name);
  const from = join(ROOT, 'node_modules', name);
  await fs.cp(from, join(target, 'node_modules', name), { recursive: true,
    filter: path => !/\/(test|examples|build|node_modules)$/.test(path.slice(from.length)) });
  const { dependencies = {} } = JSON.parse(await fs.readFile(join(from, 'package.json'), 'utf8'));
  for (const dependency of Object.keys(dependencies)) await copyModule(dependency, target, seen);
}

async function writeDates(target) {
  const apps = await fs.readdir(join(target, 'apps'));
  await fs.mkdir(join(target, 'build'), { recursive: true });
  await fs.writeFile(join(target, 'build/app-dates.json'), JSON.stringify(fromGit(ROOT, apps)));
}

async function buildManager(target, { payload } = {}) {
  await fs.rm(target, { recursive: true, force: true });
  const own = (await fs.readdir(join(ROOT, 'mobile/node'))).map(name => 'mobile/node/' + name);
  for (const file of [...await packed(), ...own]) {
    if (file !== 'package.json' && !PAGE_ONLY.test(file)) await copy(file, target);
  }
  for (const file of Object.keys(WORDS).filter(name => !PAGE_ONLY.test(name))) {
    await fs.writeFile(join(target, file), reword(file, await fs.readFile(join(ROOT, file), 'utf8')));
  }
  await writePackage(target);
  const { dependencies } = JSON.parse(await fs.readFile(join(ROOT, 'package.json'), 'utf8'));
  for (const name of Object.keys(dependencies)) await copyModule(name, target);
  for (const [file, change] of patched) {
    const path = join(target, 'node_modules/ssh2', file);
    await fs.writeFile(path, change(await fs.readFile(path, 'utf8')));
  }
  await writeDates(target);
  if (payload) await fs.cp(payload, join(target, 'payload'), { recursive: true });
}

module.exports = { ROOT, buildManager, packed };
