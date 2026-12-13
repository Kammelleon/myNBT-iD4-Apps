// SPDX-License-Identifier: GPL-3.0-only
// prepare the Sport files and the local symbol map for Apps Manager
const fs = require('node:fs/promises');
const { join, resolve } = require('node:path');
const { loadPayload } = require('./descriptor');

async function stage(source, target) {
  const { files } = await loadPayload(source, true);
  const symbols = await fs.readFile(join(source, 'symbols.txt'));
  await fs.mkdir(target, { recursive: true });
  await fs.rm(join(target, 'sport_panel'), { force: true });
  for (const [name, data] of Object.entries(files)) await fs.writeFile(join(target, name), data);
  await fs.writeFile(join(target, 'symbols.txt'), symbols);
}

if (require.main === module) {
  const build = resolve(__dirname, '../../../build');
  const source = join(build, 'boost-sport', 'page', 'payload');
  const target = join(build, 'payload', 'boost-sport');
  stage(source, target).then(() => console.log('Staged ' + target)).catch(error => {
    console.error(error.message);
    process.exitCode = 1;
  });
}

module.exports = { stage };
