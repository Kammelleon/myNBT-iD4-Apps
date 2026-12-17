// SPDX-License-Identifier: GPL-3.0-only
const { BoostAndTorqueNbt } = require('./remote');
const { loadPayload } = require('./payload');
const operations = require('./install');
const diagnostics = require('./diagnostics');
const { PAYLOAD } = require('./paths');
const { FIELDS, fromProfile } = require('./dids');

module.exports = {
  fileCount: PAYLOAD.length,
  settingsFields: FIELDS,
  fromProfile,
  remote: transport => new BoostAndTorqueNbt(transport),
  loadPayload,
  ...operations,
  ...diagnostics,
};
