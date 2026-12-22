// SPDX-License-Identifier: GPL-3.0-only
const { BoostAndTorqueNbt } = require('./remote');
const { loadPayload } = require('./payload');
const operations = require('./install');
const diagnostics = require('./diagnostics');
const { PAYLOAD } = require('./paths');
const { FIELDS, fromProfile } = require('./dids');
const { FIELD, NOTE } = require('#nbt/units-setting');

module.exports = {
  fileCount: PAYLOAD.length,
  settingsFields: [...FIELDS, FIELD],
  settingsTitle: 'Engine control unit values and units',
  settingsNote: 'Detect control units fills the engine values for your car, or enter your control unit\'s DIDs. ' +
    NOTE,
  fromProfile,
  remote: transport => new BoostAndTorqueNbt(transport),
  loadPayload,
  ...operations,
  ...diagnostics,
};
