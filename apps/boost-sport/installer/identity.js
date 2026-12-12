// SPDX-License-Identifier: GPL-3.0-only
// refuses another app's files, or damaged ones, under the Sport names
const { InstallError } = require('#nbt/errors');
const { LIBRARY, MANIFEST, NAME } = require('./paths');

const XML = NAME + '.xml';
const TEXTS = NAME + '_ALL_Texts.zip';
const marks = {
  [LIBRARY]: [NAME + '\0', 'boost-sport-frame\0'],
  [MANIFEST]: ['<name>' + NAME + '</name>', '{pluginDir}/' + LIBRARY + '<', '<id>216</id>',
    '{pluginDir}/' + XML + '<', '{pluginDir}/' + TEXTS + '<'],
  [XML]: ['<pluginApps>', 'text="Boost Sport"', '<raImageModel id="31"/>', '</pluginApps>'],
};

function validateIdentity(files) {
  for (const [name, expected] of Object.entries(marks)) {
    const text = files[name].toString('latin1');
    if (expected.some(mark => !text.includes(mark))) throw new InstallError(name + ' is not a Boost Sport file');
  }
  if (files[TEXTS].subarray(0, 4).toString('latin1') !== 'PK\x03\x04') {
    throw new InstallError(TEXTS + ' is not a zip archive');
  }
}

module.exports = { validateIdentity };
