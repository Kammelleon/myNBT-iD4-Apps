// SPDX-License-Identifier: GPL-3.0-only
const { BoostAndTorqueNbt } = require('./remote');
const { loadPayload } = require('./payload');
const operations = require('./install');
const diagnostics = require('./diagnostics');
const { PAYLOAD } = require('./paths');
const { TABLE_FIELD, detectTable } = require('./dids');
const { FIELD, NOTE } = require('#nbt/units-setting');

module.exports = {
  fileCount: PAYLOAD.length,
  settingsFields: [TABLE_FIELD, FIELD],
  settingsTitle: 'Engine control unit table and units',
  settingsNote: 'Detect control units picks the table for your car. Without a table, boost is not read. ' + NOTE,
  fromProfile: detectTable,
  manualChoices: false,
  remote: transport => new BoostAndTorqueNbt(transport),
  loadPayload,
  ...operations,
  ...diagnostics,
};
