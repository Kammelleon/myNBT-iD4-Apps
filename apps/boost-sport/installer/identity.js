// SPDX-License-Identifier: GPL-3.0-only
// refuses another app's files, or damaged ones, under the Sport names
const { InstallError } = require('#nbt/errors');
const { entries } = require('./archive');
const { LIBRARY, MANIFEST, NAME } = require('./paths');

const XML = NAME + '.xml';
const TEXTS = NAME + '_ALL_Texts.zip';
const library = [NAME + '\0', 'boost-sport-want\0', '_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0'];
const IMAGES = NAME + '_ALL_Images.zip';
const manifest = {
  ImageDBFile: '{pluginDir}/' + IMAGES,
  name: NAME, file: '{pluginDir}/' + LIBRARY, id: '216',
  DescFile: '{pluginDir}/' + XML, TextDBFile: '{pluginDir}/' + TEXTS,
};
const page = ['<pluginApps>', 'text="Boost Sport"', '<imageIdModel id="31" imageId="55000"',
  '<image id="131" model="31">', '</pluginApps>'];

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

function validateImages(data, track, timer) {
  const ranges = track
    ? [[55000, 55056], [55100, 55140], [55160, 55171], [55200, 55298], [55300, 55330]]
    : [[55000, 55036], [55040, 55054], [55100, 55125], [55130, 55150],
       [55160, 55171], [55200, 55361], [55400, 55561]];
  if (timer) ranges.push([55600, 55976]);
  const png = Buffer.from('89504e470d0a1a0a', 'hex');
  try {
    const images = entries(data, 899999);
    for (const [first, last] of ranges) {
      for (let id = first; id <= last; ++id) {
        const name = id + '.png';
        if (!images.get(name)?.subarray(0, 8).equals(png)) throw new Error(name);
        images.delete(name);
      }
    }
    if (images.size) throw new Error('unexpected images');
  } catch (error) {
    throw new InstallError(IMAGES + ' is damaged: ' + error.message);
  }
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
  validateImages(files[IMAGES], description.includes('<imageIdModel id="52" imageId="55300"'),
    description.includes('<imageIdModel id="200" imageId="55600"'));
}

module.exports = { validateIdentity };
