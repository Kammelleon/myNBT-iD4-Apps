// SPDX-License-Identifier: GPL-3.0-only
// refuses another app's files, or damaged ones, under the Sport names
const { InstallError } = require('#nbt/errors');
const { entries } = require('./archive');
const { LIBRARY, MANIFEST, NAME } = require('./paths');

const XML = NAME + '.xml';
const TEXTS = NAME + '_ALL_Texts.zip';
const library = [NAME + '\0', 'boost-sport-frame\0'];
const manifest = {
  name: NAME, file: '{pluginDir}/' + LIBRARY, id: '216',
  DescFile: '{pluginDir}/' + XML, TextDBFile: '{pluginDir}/' + TEXTS,
};
const page = ['<pluginApps>', 'text="Boost Sport"', '<raImageModel id="31"/>', '<image id="100" model="31">',
  '</pluginApps>'];

const refuse = name => {
  throw new InstallError(name + ' is not a Boost Sport file');
};
// what the head unit reads: a value inside a comment does not count
const visible = data => data.toString('latin1').replace(/<!--[\s\S]*?-->/g, '');
const values = (text, tag) =>
  [...text.matchAll(new RegExp('<' + tag + '>([^<]*)</' + tag + '>', 'g'))].map(match => match[1].trim());

function validateTexts(data) {
  let files;
  try {
    files = entries(data);
  } catch (error) {
    throw new InstallError(TEXTS + ' is damaged: ' + error.message);
  }
  const sport = text => text.toString('utf8').includes('\n1=Boost Sport\n');
  if (!files.size || ![...files.values()].every(sport)) refuse(TEXTS);
}

function validateIdentity(files) {
  const binary = files[LIBRARY].toString('latin1');
  if (library.some(mark => !binary.includes(mark))) refuse(LIBRARY);
  const plugin = visible(files[MANIFEST]);
  for (const [tag, expected] of Object.entries(manifest)) {
    const found = values(plugin, tag);
    if (found.length !== 1 || found[0] !== expected) refuse(MANIFEST);
  }
  const description = visible(files[XML]);
  if (page.some(mark => !description.includes(mark))) refuse(XML);
  validateTexts(files[TEXTS]);
}

module.exports = { validateIdentity };
