// SPDX-License-Identifier: GPL-3.0-only
// identify Tuning Health files before installation
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Health"', '<imageIdModel id="31" imageId="55000"',
  '<image id="131" model="31">', '<imageIdModel id="33" imageId="55006"', '</pluginApps>'];
const ranges = () => [[55000, 55093], [55100, 55152], [55200, 55374],
  [55400, 55574], [55600, 55637], [55640, 55669], [55700, 55752]];

const label = 'a Tuning Health';
const validateIdentity = sportIdentity(paths, { label, etch: '226', page, menu: 'Health', ranges });

module.exports = { validateIdentity };
