// SPDX-License-Identifier: GPL-3.0-only
// the standalone Boost and Torque page, its dials and their shared blade images
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Boost and Torque"', '<imageIdModel id="31" imageId="55000"',
  '<imageIdModel id="33" imageId="55004"', '<image id="131" model="31">', '</pluginApps>'];
const ranges = () => [[55000, 55080]];
const validateIdentity = sportIdentity({ ...paths, PREFIX: 'boost-and-torque' }, {
  label: 'a Boost and Torque', etch: '214', menu: 'Boost', page, ranges,
});

module.exports = { validateIdentity };
