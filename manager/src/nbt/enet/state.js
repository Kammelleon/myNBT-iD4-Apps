// SPDX-License-Identifier: GPL-3.0-only
// A durable record of the head unit's original SSH state, written before anything is opened. A close is
// refused unless a matching record proves the unit started from debug-off with port 22 refused. The record
// is bound to one vehicle by VIN, identity and head-unit address, so it cannot be used to close another.
const { randomUUID } = require('node:crypto');
const fs = require('node:fs/promises');
const { dirname, join } = require('node:path');
const { InstallError } = require('../errors');

const SCHEMA = 'nbt-ssh-state-v1';
const PHASES = ['opening', 'opened', 'closing', 'closed'];
const VIN = /^[A-HJ-NPR-Z0-9]{17}$/;
const IPV4 = /^\d{1,3}(\.\d{1,3}){3}$/;

// a sortable, collision-resistant file name: 20261221T230818Z_<uuid>.json
function statePath(folder, now = () => new Date()) {
  const stamp = now().toISOString().replace(/[-:]/g, '').replace(/\.\d{3}Z$/, 'Z');
  return join(folder, stamp + '_' + randomUUID().replace(/-/g, '') + '.json');
}

// a record is eligible only if it proves a clean starting point this application itself saved, bound to one
// vehicle by a VIN, a non-empty hardware identity and a real head-unit address
function validRecord(record) {
  return !!record && typeof record === 'object' &&
    record.schema === SCHEMA &&
    record.debug_initial === 0 &&
    record.ssh_tcp_initial === 'refused' &&
    PHASES.includes(record.phase) &&
    Array.isArray(record.identity) && record.identity.length > 0 &&
    record.identity.every(item => typeof item === 'string' && item.length > 0) &&
    typeof record.vin === 'string' && VIN.test(record.vin) &&
    typeof record.hu_ip === 'string' && IPV4.test(record.hu_ip);
}

// the phase index already persisted at path, or null when there is no record yet. A read that fails for any
// reason other than a missing file is propagated, so a transient error cannot silently bypass the guard.
async function persistedPhase(path) {
  let text;
  try {
    text = await fs.readFile(path, 'utf8');
  } catch (error) {
    if (error.code === 'ENOENT') return null;
    throw new InstallError('Could not read the existing SSH state record: ' + error.message);
  }
  try {
    const current = JSON.parse(text);
    return PHASES.includes(current.phase) ? PHASES.indexOf(current.phase) : null;
  } catch {
    return null;   // an unparseable file holds no rankable phase
  }
}

// one in-process chain per path serializes the read-check-replace below, so two overlapping updates to the
// same record cannot interleave (a second process is not part of this application's model)
const chains = new Map();
function serialize(path, work) {
  const run = (chains.get(path) || Promise.resolve()).then(work, work);
  const settled = run.then(() => {}, () => {});
  chains.set(path, settled);
  settled.finally(() => { if (chains.get(path) === settled) chains.delete(path); });
  return run;
}

const NO_LINKS = new Set(['EPERM', 'EACCES', 'ENOTSUP', 'EOPNOTSUPP', 'ENOSYS']);

// a hard link shows a finished file and never replaces one; Android refuses links to apps
async function createOnce(temp, path, link) {
  try {
    return await link(temp, path);
  } catch (error) {
    if (!NO_LINKS.has(error.code)) throw error;
  }
  // rename would replace a record, so the claim keeps a second writer out between the check and the rename
  const claim = path + '.new';
  await fs.writeFile(claim, '', { flag: 'wx', mode: 0o600 });
  try {
    if (await fs.stat(path).catch(error => { if (error.code !== 'ENOENT') throw error; })) {
      throw Object.assign(new Error('The record exists.'), { code: 'EEXIST' });
    }
    await fs.rename(temp, path);
  } finally {
    await fs.unlink(claim).catch(() => {});
  }
}

// create=true refuses to overwrite an existing file (the original state is written exactly once);
// create=false atomically replaces it for a later phase update. advanceOnly makes a write to a phase the
// record has already reached a no-op, so recording a terminal phase twice keeps the first file untouched
// (its original timestamps included) instead of rewriting it.
function saveState(path, record, { create = false, advanceOnly = false, link = fs.link } = {}) {
  return serialize(path, async () => {
    const folder = dirname(path);
    const temp = join(folder, randomUUID() + '.tmp');
    try {
      // a phase update never moves the record backward, so a stale or overlapping write cannot resurrect a
      // later phase (e.g. turn a recorded "closed" back into "opened"); equal phases still re-write in place
      if (!create) {
        const already = await persistedPhase(path);
        if (already !== null) {
          const target = PHASES.indexOf(record.phase);
          if (advanceOnly && target <= already) return;   // already at or past this phase: leave the file as is
          if (target < already) {
            throw new InstallError('A newer SSH state (' + PHASES[already] + ') is already recorded; ' +
              'not moving it back to ' + record.phase + '.');
          }
        }
      }
      await fs.mkdir(folder, { recursive: true, mode: 0o700 });
      await fs.writeFile(temp, JSON.stringify(record, null, 2) + '\n', { flag: 'wx', mode: 0o600, flush: true });
      if (create) await createOnce(temp, path, link);   // EEXIST if the original-state file is already there
      else await fs.rename(temp, path);         // atomic replace for a phase update
    } catch (error) {
      if (error instanceof InstallError) throw error;
      if (create && error.code === 'EEXIST') {
        throw new InstallError('An original-state file already exists; it will not be overwritten.');
      }
      throw new InstallError('Could not write the SSH state record on the PC: ' + error.message);
    } finally {
      await fs.unlink(temp).catch(() => {});
    }
  });
}

async function loadState(path) {
  let record;
  try {
    record = JSON.parse(await fs.readFile(path, 'utf8'));
  } catch (error) {
    throw new InstallError('Cannot read the original-state record; a restore is blocked.');
  }
  if (!validRecord(record)) {
    throw new InstallError('No eligible original-state record from this application; a restore is blocked.');
  }
  return record;
}

module.exports = { SCHEMA, PHASES, statePath, validRecord, saveState, loadState };
