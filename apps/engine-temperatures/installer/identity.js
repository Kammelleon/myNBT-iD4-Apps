// SPDX-License-Identifier: GPL-3.0-only
// identity checks for the Temperatures payload
const { sportIdentity } = require('#nbt/sport-identity');
const { InstallError } = require('#nbt/errors');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Temperatures"', '<imageIdModel id="200" imageId="55000"',
  '<image id="300" model="200">', '</pluginApps>'];
const ranges = description => {
  if (description.includes('<imageIdModel id="202" imageId="55004"'))
    return [[55000, 55201]];
  if (description.includes('<imageIdModel id="202" imageId="55010"'))
    return [[55000, 55003], [55010, 55097], [55100, 55141], [55150, 55177], [55199, 55227], [55354, 55354]];
  throw new InstallError(paths.NAME + ' description is not a Temperatures file');
};

const label = 'a Temperatures';
const validateIdentity = sportIdentity(paths, { label, etch: '225', page, menu: 'Temperatures', ranges });

module.exports = { validateIdentity };
