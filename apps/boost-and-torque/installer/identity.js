// SPDX-License-Identifier: GPL-3.0-only
// the description and image ranges of each Boost and Torque style
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Boost and Torque"', '<imageIdModel id="31" imageId="55000"', '</pluginApps>'];
const styles = {
  basic: {
    marks: ['<image id="100" model="31">', '<imageIdModel id="33" imageId="55000"',
      '<imageIdModel id="35" imageId="55100"', '<raDataModel id="32"'],
    ranges: [[55000, 55040], [55100, 55140]],
  },
  gauges: {
    marks: ['<image id="131" model="31">', '<imageIdModel id="33" imageId="55004"',
      '<imageIdModel id="61" imageId="55120"'],
    ranges: [[55000, 55111], [55120, 55231]],
  },
  bars: {
    marks: ['<image id="131" model="31">', '<imageIdModel id="33" imageId="55010"'],
    ranges: [[55000, 55007], [55010, 55137], [55140, 55187]],
  },
  classic: {
    marks: ['<image id="131" model="31">', '<imageIdModel id="33" imageId="55001"',
      '<imageIdModel id="49" imageId="55100"', '<raDataModel id="67"'],
    ranges: [[55000, 55065], [55100, 55165]],
  },
};
const validateIdentity = sportIdentity({ ...paths, PREFIX: 'boost-and-torque' }, {
  label: 'a Boost and Torque', etch: '214', menu: 'Boost', page, styles,
});

module.exports = { validateIdentity };
