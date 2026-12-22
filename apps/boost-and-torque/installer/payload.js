// SPDX-License-Identifier: GPL-3.0-only
// check the installed dial images alongside the page library
const { loadPayload: loadPage } = require('#nbt/page-payload');
const { validateIdentity } = require('./identity');
const paths = require('./paths');

async function loadPayload(directory, install = false) {
  const payload = await loadPage(paths, directory, install);
  if (install) payload.style = validateIdentity(payload.files);
  return payload;
}

module.exports = { loadPayload };
