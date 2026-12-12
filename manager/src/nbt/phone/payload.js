// SPDX-License-Identifier: GPL-3.0-only
// verify the phone manifest before sending any commands
const { readFileSync } = require('node:fs');
const { readFile, realpath } = require('node:fs/promises');
const { createHash } = require('node:crypto');
const { join, relative, isAbsolute, sep } = require('node:path');
const { InstallError } = require('#nbt/errors');
const { RT, PLUGIN, LOCK, RECORDS } = require('./paths');

const OLD_PAYLOAD = 'The package is from before the slots (2026-12-06): rebuild it with make_payload.py.';
const components = path => typeof path === 'string' && path.split('/').every(part =>
  part.length && !/[^a-zA-Z0-9._-]/.test(part) && part !== '.' && part !== '..');

const LOADER = [PLUGIN + '/libNbtAndroidAuto.so', PLUGIN + '/NbtAndroidAuto.manifest'];
const RESERVED = new Set([LOCK, 'version', ...RECORDS]);
const flatName = name => /^[a-zA-Z0-9._-]+$/.test(name) && name !== '.' && name !== '..' && !name.endsWith('.tmp');

// one file per target: a flat name in the slot or in the runtime folder, or one of the loader pair
function validEntry({ source, target, mode, data }) {
  if (!components(source) || typeof mode !== 'string' || !/^[0-7]{3,4}$/.test(mode) || !data.length) return false;
  if (LOADER.includes(target)) return true;
  const base = ['{slot}', RT].find(path => typeof target === 'string' && target.startsWith(path + '/'));
  const name = base && target.slice(base.length + 1);
  return Boolean(name) && flatName(name) && !RESERVED.has(name) && name !== 'slot';
}

function checkComplete(entries) {
  const targets = entries.map(entry => entry.target);
  const missing = [...LOADER, '{slot}/boot.sh'].filter(target => !targets.includes(target));
  if (missing.length) throw new InstallError('Invalid payload: missing ' + missing.join(', '));
  if (new Set(targets).size !== targets.length) throw new InstallError('Invalid payload: a target is listed twice');
}

async function loadPayload(directory) {
  const manifestPath = join(directory, 'manifest.json');
  let manifest;
  try {
    manifest = JSON.parse(await readFile(manifestPath, 'utf8'));
  } catch (error) {
    if (error.code === 'ENOENT') throw new InstallError('Payload missing: ' + manifestPath);
    throw error;
  }
  const root = await realpath(directory);
  const entries = [];
  for (const entry of manifest.files) {
    if (!components(entry.source)) throw new InstallError('Invalid payload source: ' + entry.source);
    const path = await realpath(join(root, entry.source));
    const local = relative(root, path);
    if (!local || isAbsolute(local) || local === '..' || local.startsWith('..' + sep)) {
      throw new InstallError('Invalid payload source: ' + entry.source);
    }
    const data = await readFile(path);
    if (createHash('sha256').update(data).digest('hex') !== entry.sha256) {
      throw new InstallError('Payload damaged: ' + entry.source);
    }
    entries.push({ ...entry, data });
  }
  if (manifest.layout !== 'slots') throw new InstallError(OLD_PAYLOAD);
  for (const entry of entries) {
    if (!validEntry(entry)) throw new InstallError('Invalid payload target or mode: ' + entry.target);
  }
  checkComplete(entries);
  const version = manifest.version ?? '?';
  if (typeof version !== 'string' || /[^\x20-\x7e]/.test(version)) {
    throw new InstallError('Invalid payload version: ' + version);
  }
  return { providers: version, files: entries };
}

function fileCount(directory) {
  try {
    const manifest = JSON.parse(readFileSync(join(directory, 'manifest.json'), 'utf8'));
    return Array.isArray(manifest.files) ? manifest.files.length : 0;
  } catch (error) {
    if (error.code === 'ENOENT' || error instanceof SyntaxError) return 0;
    throw error;
  }
}

module.exports = { loadPayload, fileCount };
