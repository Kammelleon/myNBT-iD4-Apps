// SPDX-License-Identifier: GPL-3.0-only
// the standalone Boost and Torque page, its dials and bars
const { sportIdentity } = require('#nbt/sport-identity');
const { InstallError } = require('#nbt/errors');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Boost and Torque"', '<imageIdModel id="31" imageId="55000"',
  '<image id="131" model="31">', '</pluginApps>'];
const ranges = description => {
  if (description.includes('<imageIdModel id="33" imageId="55004"'))
    return [[55000, 55080]];
  if (description.includes('<imageIdModel id="33" imageId="55010"'))
    return [[55000, 55007], [55010, 55137], [55140, 55187]];
  throw new InstallError(paths.NAME + ' description is not a Boost and Torque file');
};
const validateIdentity = sportIdentity({ ...paths, PREFIX: 'boost-and-torque' }, {
  label: 'a Boost and Torque', etch: '214', menu: 'Boost', page, ranges,
});

module.exports = { validateIdentity };
