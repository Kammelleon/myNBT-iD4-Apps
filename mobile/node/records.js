// SPDX-License-Identifier: GPL-3.0-only
// saves the records of the original SSH state outside the app and adds them again: deleting the app deletes them
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { InstallError } = require('#nbt/errors');
const { saveState, statePath, validRecord } = require('#nbt/enet/state');

const MAX_LENGTH = 64 * 1024;
const REFUSED = 'This file is not an SSH record of this app. Nothing was changed.';
const NONE = 'No SSH record is saved on this phone. The app saves one when it opens SSH.';

function parse(text) {
  if (typeof text !== 'string' || text.length > MAX_LENGTH) return null;
  try {
    return JSON.parse(text);
  } catch {
    return null;
  }
}

// Close SSH sorts the records by this time, so one without it would block the others
const hasTime = ({ created_utc: time }) => !Number.isNaN(Date.parse(time)) && new Date(time).toISOString() === time;

function createRecords({ folder, share }) {
  async function saved() {
    const names = await fs.readdir(folder).catch(error => {
      if (error.code === 'ENOENT') return [];
      throw error;
    });
    return names.filter(name => name.endsWith('.json')).map(name => join(folder, name));
  }

  async function save() {
    if (!(await saved()).length) throw new InstallError(NONE);
    await share(folder);
  }

  // a copy of a saved record can only move it to a later phase
  async function add(text) {
    const record = parse(text);
    if (!validRecord(record) || !hasTime(record)) throw new InstallError(REFUSED);
    let path;
    for (const file of await saved()) {
      const other = parse(await fs.readFile(file, 'utf8'));
      if (other?.vin === record.vin && other.created_utc === record.created_utc) path = file;
    }
    if (path) await saveState(path, record, { advanceOnly: true });
    else await saveState(statePath(folder, () => new Date(record.created_utc)), record, { create: true });
    return { vinEnd: record.vin.slice(-7) };
  }
  return { add, save };
}

module.exports = { createRecords };
