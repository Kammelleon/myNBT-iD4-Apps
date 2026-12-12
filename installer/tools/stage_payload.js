// SPDX-License-Identifier: GPL-3.0-only
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { FILES, READER } = require('#boost/paths');
const { loadPayload } = require('#boost/payload');

async function stage(page, reader) {
  if (!page || !reader) throw new Error('Usage: node installer/tools/stage_payload.js <page-output> <nbt_boost>');
  const archive = await fs.stat(join(page, 'payload')).catch(error => {
    if (error.code !== 'ENOENT') throw error;
  });
  const source = archive?.isDirectory() ? join(page, 'payload') : page;
  const { files } = await loadPayload(source);
  const bytes = await Promise.all([...FILES, 'symbols.txt', READER].map(async name => {
    const data = files[name] ?? await fs.readFile(name === READER ? reader : join(source, name));
    if (!data.length) throw new Error('Empty payload file: ' + name);
    return [name, data];
  }));

  const target = join('build', 'payload', 'boost-and-torque');
  await fs.mkdir(target, { recursive: true });
  for (const [name, data] of bytes) await fs.writeFile(join(target, name), data);
  console.log('Staged ' + target);
}

stage(...process.argv.slice(2)).catch(error => {
  console.error(error.message);
  process.exitCode = 1;
});
