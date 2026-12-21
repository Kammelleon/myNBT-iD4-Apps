// SPDX-License-Identifier: GPL-3.0-only
// load the Boost page and its reader for installation
const { loadPayload: loadPage } = require('#nbt/page-payload');
const { validateIdentity } = require('./identity');
const paths = require('./paths');

async function loadPayload(directory, install = false) {
  const payload = await loadPage(paths, directory, install);
  if (install) validateIdentity(payload.files);
  return payload;
}

module.exports = { loadPayload };
