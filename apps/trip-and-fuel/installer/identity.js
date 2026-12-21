// SPDX-License-Identifier: GPL-3.0-only
// identify the files that belong to Trip and Fuel
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Trip and Fuel"', '<imageIdModel id="31" imageId="55000"',
  '<image id="131" model="31">', '</pluginApps>'];
const ranges = description => description.includes('<imageIdModel id="32" imageId="55001"')
  ? [[55000, 55002], [55010, 55057], [55060, 55123], [55130, 55166], [55170, 55367]]
  : [[55000, 55998], [56000, 56082], [57000, 57028]];

const label = 'a Trip and Fuel';
const validateIdentity = sportIdentity(paths, { label, etch: '223', page, menu: 'Trip and Fuel', ranges });

module.exports = { validateIdentity };
