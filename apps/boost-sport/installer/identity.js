// SPDX-License-Identifier: GPL-3.0-only
// what makes a file Performance's own
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Performance"', '<imageIdModel id="31" imageId="55000"',
  '<image id="131" model="31">', '<imageIdModel id="33" imageId="55010"', '</pluginApps>'];
const ranges = () => [[55000, 55007], [55010, 55073], [55100, 55121], [55130, 55141], [55145, 55156],
  [55160, 55171], [55175, 55186], [55190, 55201]];

const label = 'a Performance';
const validateIdentity = sportIdentity(paths, { label, etch: '216', page, menu: 'Performance', ranges });

module.exports = { validateIdentity };
