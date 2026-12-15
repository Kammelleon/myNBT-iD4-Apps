// SPDX-License-Identifier: GPL-3.0-only
// read and verify a phone release package before sending any commands
const { createHash } = require('node:crypto');
const { InstallError } = require('#nbt/errors');
const { entries: unzip } = require('#nbt/zip-entries');
const { RT, PLUGIN, LOCK, RECORDS, REQUIRED } = require('./paths');

const LARGEST = 32 * 1024 * 1024;
const MANIFEST = /^([^/]+\/)?payload\/manifest\.json$/;
const NAME = /^[a-zA-Z0-9][a-zA-Z0-9._-]*$/;
const LOADER = [PLUGIN + '/libNbtAndroidAuto.so', PLUGIN + '/NbtAndroidAuto.manifest'];
// what the installer and the driver's settings write; a package must not decide or replace them
const RESERVED = new Set([LOCK, ...RECORDS, 'version', 'slot', 'disabled', 'boot.guard', 'gateway', 'vid.dpi']);

// a program or data file of the slot, the loader pair, or a picture or font both slots share; a setting is never
// part of a package
function validTarget(target) {
  if (typeof target !== 'string') return false;
  if (LOADER.includes(target)) return true;
  const slot = target.startsWith('{slot}/') ? target.slice('{slot}/'.length) : undefined;
  if (slot !== undefined) return NAME.test(slot) && !RESERVED.has(slot) && !slot.endsWith('.tmp');
  const shared = target.startsWith(RT + '/') ? target.slice(RT.length + 1) : '';
  return NAME.test(shared) && /\.(png|font)$/.test(shared);
}

function checkComplete(files) {
  const targets = files.map(file => file.target);
  const missing = [...LOADER, ...REQUIRED.map(name => '{slot}/' + name)].filter(target => !targets.includes(target));
  if (missing.length) throw new InstallError('Invalid package: missing ' + missing.join(', '));
  if (new Set(targets).size !== targets.length) throw new InstallError('Invalid package: a target is listed twice');
}

function parse(bytes) {
  try {
    const contents = unzip(bytes, LARGEST, LARGEST);
    const name = [...contents.keys()].find(path => MANIFEST.test(path));
    if (!name) throw new Error('no payload/manifest.json');
    const manifest = JSON.parse(contents.get(name).toString('utf8'));
    return { contents, manifest, folder: name.slice(0, -'manifest.json'.length) };
  } catch (error) {
    throw new InstallError('Package damaged: ' + error.message);
  }
}

function loadPackage(bytes) {
  const { contents, manifest, folder } = parse(bytes);
  if (manifest?.layout !== 'slots' || !Array.isArray(manifest.files)) {
    throw new InstallError('Unknown package format. This version needs a newer Apps Manager, or is too old for it.');
  }
  const { version } = manifest;
  if (typeof version !== 'string' || !/^[\x21-\x7e]{1,64}$/.test(version)) {
    throw new InstallError('Invalid package version: ' + version);
  }
  const files = manifest.files.map(({ source, target, mode, sha256 }) => {
    const data = typeof source === 'string' ? contents.get(folder + source) : undefined;
    if (!data?.length || createHash('sha256').update(data).digest('hex') !== sha256) {
      throw new InstallError('Package damaged: ' + source);
    }
    if (!validTarget(target) || !/^[0-7]{3}$/.test(mode)) {
      throw new InstallError('Invalid package target or mode: ' + target);
    }
    return { source, target, mode, data };
  });
  checkComplete(files);
  return { providers: version, files };
}

module.exports = { loadPackage };
