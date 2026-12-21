// SPDX-License-Identifier: GPL-3.0-only
// what makes a file the Acceleration Timer's own
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Acceleration"', '<imageIdModel id="200" imageId="55600"',
  '<image id="300" model="200">', '</pluginApps>'];
// the default design, or the one with bars
const ranges = description => description.includes('<imageIdModel id="209" imageId="55612"')
  ? [[55600, 55820]] : [[55600, 55830]];

const label = 'an Acceleration Timer';
const validateIdentity = sportIdentity(paths, { label, etch: '217', page, menu: 'Acceleration', ranges });

module.exports = { validateIdentity };
