// SPDX-License-Identifier: GPL-3.0-only
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { loadPayload } = require('#nbt/page-payload');
const apps = {
  'boost-and-torque': require('#boost/paths'),
  'engine-temperatures': require('../../apps/engine-temperatures/installer/paths'),
  'fault-codes': require('../../apps/fault-codes/installer/paths'),
};

async function required(path, label) {
  const bytes = await fs.readFile(path).catch(error => {
    if (error.code === 'ENOENT') throw new Error(label + ' missing: ' + path);
    throw error;
  });
  if (!bytes.length) throw new Error(label + ' is empty: ' + path);
  return bytes;
}

async function stage(...args) {
  const id = Object.hasOwn(apps, args[0]) ? args.shift() : 'boost-and-torque';
  const paths = apps[id];
  const [page, reader = id === 'fault-codes' ? join('build', id, 'reader', paths.READER) : undefined,
    texts = id === 'fault-codes' ? join('apps', id, 'texts', paths.TEXTS) : undefined] = args;
  if (!page || (paths.READER && !reader)) {
    throw new Error('Usage: node manager/tools/stage_payload.js [app-id] <page-output> [reader] [texts]');
  }
  const sideFiles = {};
  if (reader) sideFiles[paths.READER] = await required(reader, paths.READER + ' reader');
  if (texts) sideFiles[paths.TEXTS] = await required(texts, paths.TEXTS + ' fault descriptions');
  const archive = await fs.stat(join(page, 'payload')).catch(error => {
    if (error.code !== 'ENOENT') throw error;
  });
  const source = archive?.isDirectory() ? join(page, 'payload') : page;
  const { files } = await loadPayload(paths, source);
  const bytes = await Promise.all([...paths.PAYLOAD, 'symbols.txt'].map(async name => {
    const data = files[name] ?? sideFiles[name] ?? await fs.readFile(join(source, name));
    if (!data.length) throw new Error('Empty payload file: ' + name);
    return [name, data];
  }));

  const target = join('build', 'payload', id);
  await fs.mkdir(target, { recursive: true });
  for (const name of paths.OBSOLETE) await fs.rm(join(target, name), { force: true });
  for (const [name, data] of bytes) await fs.writeFile(join(target, name), data);
  console.log('Staged ' + target);
}

stage(...process.argv.slice(2)).catch(error => {
  console.error(error.message);
  process.exitCode = 1;
});
