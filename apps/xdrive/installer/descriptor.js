// SPDX-License-Identifier: GPL-3.0-only
// Apps Manager entry point for the xDrive page
const { sportDescriptor } = require('#nbt/sport-status');
const { loadPayload, validatePayload } = require('./payload');
const { beforeRemoval } = require('./removal');
const paths = require('./paths');
const { dress } = require('#nbt/car-setting');

module.exports = { ...sportDescriptor(paths, loadPayload, validatePayload, null, { units: false }), beforeRemoval, dress };
