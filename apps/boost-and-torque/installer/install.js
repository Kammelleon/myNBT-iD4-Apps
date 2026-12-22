// SPDX-License-Identifier: GPL-3.0-only
// reject mismatched dials before sending any command
const operations = require('#nbt/page-install');
const { validateIdentity } = require('./identity');

async function install(nbt, providers, files, ...options) {
  validateIdentity(files);
  return operations.install(nbt, providers, files, ...options);
}

module.exports = { ...operations, install };
