// SPDX-License-Identifier: GPL-3.0-only
// refuses another app's files, or damaged ones, under the names of an app with a Sport page
const { InstallError } = require('./errors');
const { entries } = require('./zip-entries');

// what the head unit reads: a value inside a comment does not count
const visible = data => data.toString('latin1').replace(/<!--[\s\S]*?-->/g, '');
const values = (text, tag) =>
  [...text.matchAll(new RegExp('<' + tag + '>([^<]*)</' + tag + '>', 'g'))].map(match => match[1].trim());
const png = Buffer.from('89504e470d0a1a0a', 'hex');

// label: the app's name with its article, for errors; etch: its connector id; page: marks of its description;
// menu: its first text; ranges: description -> the image ID ranges it installs
function sportIdentity({ LIBRARY, MANIFEST, NAME, PREFIX }, { label, etch, page, menu, ranges }) {
  const XML = NAME + '.xml';
  const TEXTS = NAME + '_ALL_Texts.zip';
  const IMAGES = NAME + '_ALL_Images.zip';
  const library = [NAME + '\0', PREFIX + '-want\0', '_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\0'];
  const manifest = {
    ImageDBFile: '{pluginDir}/' + IMAGES,
    name: NAME, file: '{pluginDir}/' + LIBRARY, id: etch,
    DescFile: '{pluginDir}/' + XML, TextDBFile: '{pluginDir}/' + TEXTS,
  };
  const refuse = name => {
    throw new InstallError(name + ' is not ' + label + ' file');
  };

  function validateTexts(data) {
    let files;
    try {
      files = entries(data);
    } catch (error) {
      throw new InstallError(TEXTS + ' is damaged: ' + error.message);
    }
    const own = text => text.toString('utf8').includes('\n1=' + menu + '\n');
    if (!files.size || ![...files.values()].every(own)) refuse(TEXTS);
  }

  function validateImages(data, installed) {
    try {
      const images = entries(data, 899999);
      for (const [first, last] of installed) {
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

  return function validateIdentity(files) {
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
    validateImages(files[IMAGES], ranges(description));
  };
}

module.exports = { sportIdentity };
