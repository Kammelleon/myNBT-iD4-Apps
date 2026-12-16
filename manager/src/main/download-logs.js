// SPDX-License-Identifier: GPL-3.0-only
// the logs of every installed app in one new folder on the PC, apart from the Manager's own log
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { InstallError } = require('#nbt/errors');
const { stamp } = require('./session-log');

async function newFolder(logs) {
  await fs.mkdir(join(logs, 'nbt'), { recursive: true });
  const name = stamp(new Date());
  for (let count = 1; ; count += 1) {
    const folder = join(logs, 'nbt', name + (count > 1 ? '-' + count : ''));
    try {
      await fs.mkdir(folder);
      return folder;
    } catch (error) {
      if (error.code !== 'EEXIST') throw error;
    }
  }
}

// one app without logs does not keep the others from being saved
async function downloadLogs(apps, session, logs, log) {
  const folder = await newFolder(logs);
  const packages = new Set();
  const problems = [];
  for (const app of apps) {
    const key = app.payloadFolder ?? app.id;
    if (packages.has(key)) continue;
    packages.add(key);
    const nbt = app.remote(session);
    try {
      const { installed } = await app.status(nbt, () => {});
      if (installed) await app.saveLogs(nbt, folder, log);
    } catch (error) {
      if (/^SSH error/.test(error.message)) throw error;
      problems.push(app.name + ': ' + error.message);
      log(problems.at(-1));
    }
  }
  if (!(await fs.readdir(folder)).length) {
    await fs.rmdir(folder);
    throw new InstallError(problems.join('\n') || 'No logs: none of the apps is installed.');
  }
  return folder;
}

module.exports = { downloadLogs };
