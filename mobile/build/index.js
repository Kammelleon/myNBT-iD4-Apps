// SPDX-License-Identifier: GPL-3.0-only
// builds the phone's page and its Node files into mobile/dist
const { existsSync } = require('node:fs');
const { join } = require('node:path');
const { ROOT, buildManager } = require('./manager-files');
const { buildPage } = require('./page');

const PAYLOAD = join(ROOT, 'build/payload');

async function build(target, { page, payload = existsSync(PAYLOAD) ? PAYLOAD : undefined } = {}) {
  await buildManager(join(target, 'nodejs'), { payload });
  await buildPage(target, page);
}

if (require.main === module) {
  build(join(ROOT, 'mobile/dist')).catch(error => {
    console.error(error.message);
    process.exitCode = 1;
  });
}

module.exports = { build };
