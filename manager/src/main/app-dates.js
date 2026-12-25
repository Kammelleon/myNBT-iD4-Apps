// SPDX-License-Identifier: GPL-3.0-only
// when each app last changed: from git in a checkout, from the file the release build writes (build/app-dates.json)
// in the packaged exe
const { execFileSync } = require('node:child_process');
const { existsSync, readFileSync } = require('node:fs');
const { join } = require('node:path');

const FILE = 'build/app-dates.json';

function fromGit(root, ids) {
  const dates = {};
  for (const id of ids) {
    // a change to the app's description or docs is not an update of the app
    dates[id] = execFileSync('git', ['log', '-1', '--format=%aI', '--', `apps/${id}`, `:!apps/${id}/app.json`,
      `:!apps/${id}/**/*.md`], { cwd: root, encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] }).trim() || undefined;
  }
  return dates;
}

function appDates(root, ids) {
  try {
    return fromGit(root, ids);
  } catch {
    const file = join(root, FILE);
    return existsSync(file) ? JSON.parse(readFileSync(file, 'utf8')) : {};
  }
}

module.exports = { FILE, fromGit, appDates };
