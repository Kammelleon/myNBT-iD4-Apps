// SPDX-License-Identifier: GPL-3.0-only
// identify Tuning Health files before installation
const { sportIdentity } = require('#nbt/sport-identity');
const { InstallError } = require('#nbt/errors');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Health"', '<imageIdModel id="31" imageId="55000"',
  '<image id="131" model="31">', '</pluginApps>'];
const ranges = description => {
  if (description.includes('<imageIdModel id="33" imageId="55006"'))
    return [[55000, 55093], [55100, 55152], [55200, 55374],
      [55400, 55574], [55600, 55637], [55640, 55669], [55700, 55752]];
  if (description.includes('<imageIdModel id="33" imageId="55020"'))
    return [[55000, 55005], [55010, 55165], [55170, 55206], [55210, 55313]];
  throw new InstallError(paths.NAME + ' description is not a Tuning Health file');
};

const label = 'a Tuning Health';
const validateIdentity = sportIdentity(paths, { label, etch: '226', page, menu: 'Health', ranges });

module.exports = { validateIdentity };
