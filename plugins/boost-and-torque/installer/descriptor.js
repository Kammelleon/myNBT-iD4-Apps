// SPDX-License-Identifier: GPL-3.0-only
const { BoostAndTorqueNbt } = require('./remote');
const { loadPayload } = require('./payload');
const operations = require('./install');
const diagnostics = require('./diagnostics');
const { FILES, READER_SECONDS } = require('./paths');

module.exports = {
  name: 'Boost and torque',
  description: 'Live boost pressure and engine torque in iDrive.',
  image: 'docs/images/boost-and-torque.png',
  fileCount: FILES.length + 1,
  readerDurations: READER_SECONDS,
  remote: transport => new BoostAndTorqueNbt(transport),
  loadPayload,
  ...operations,
  ...diagnostics,
};
