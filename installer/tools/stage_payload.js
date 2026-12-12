// SPDX-License-Identifier: GPL-3.0-only
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { loadPayload } = require('#nbt/page-payload');
const apps = {
  'boost-and-torque': require('#boost/paths'),
  'engine-temperatures': require('../../apps/engine-temperatures/installer/paths'),
};

async function stage(...args) {
  const id = Object.hasOwn(apps, args[0]) ? args.shift() : 'boost-and-torque';
  const paths = apps[id];
  const [page, reader] = args;
  if (!page || (paths.READER && !reader)) {
    throw new Error('Usage: node installer/tools/stage_payload.js [app-id] <page-output> [reader]');
  }
  const archive = await fs.stat(join(page, 'payload')).catch(error => {
    if (error.code !== 'ENOENT') throw error;
  });
  const source = archive?.isDirectory() ? join(page, 'payload') : page;
  const { files } = await loadPayload(paths, source);
  const bytes = await Promise.all([...paths.PAYLOAD, 'symbols.txt'].map(async name => {
    const data = files[name] ?? await fs.readFile(name === paths.READER ? reader : join(source, name));
    if (!data.length) throw new Error('Empty payload file: ' + name);
    return [name, data];
  }));

  const target = join('build', 'payload', id);
  await fs.mkdir(target, { recursive: true });
  for (const [name, data] of bytes) await fs.writeFile(join(target, name), data);
  console.log('Staged ' + target);
}

stage(...process.argv.slice(2)).catch(error => {
  console.error(error.message);
  process.exitCode = 1;
});
