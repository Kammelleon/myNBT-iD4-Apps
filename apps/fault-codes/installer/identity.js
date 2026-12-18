// SPDX-License-Identifier: GPL-3.0-only
// identify the files that belong to Fault codes
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Fault codes"', '<imageIdModel id="31" imageId="55000"',
  '<image id="131" model="31">', '</pluginApps>'];
const ranges = () => [[55000, 55197], [56000, 56001]];

const label = 'a Fault codes app';
const validateIdentity = sportIdentity(paths, { label, etch: '225', page, menu: 'Fault codes', ranges });

module.exports = { validateIdentity };
