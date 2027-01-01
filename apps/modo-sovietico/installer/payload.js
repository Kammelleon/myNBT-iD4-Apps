// SPDX-License-Identifier: GPL-3.0-only
// the native Modo Sovietico page payload
const { loadPayload: loadPage } = require('#nbt/page-payload');
const { validateSportPayload } = require('#nbt/sport-page');
const { validateIdentity } = require('./identity');
const paths = require('./paths');

const validatePayload = (files, providers, words) =>
  validateSportPayload(paths, files, providers, validateIdentity, words);

async function loadPayload(directory, install = false) {
  const payload = await loadPage(paths, directory, install);
  if (install) payload.style = validatePayload(payload.files, payload.providers);
  return payload;
}

module.exports = { loadPayload, validatePayload };
