// SPDX-License-Identifier: GPL-3.0-only
// refuses another app's files, or damaged ones, under the names of an app with a Sport page
const { InstallError } = require('./errors');
const { translated } = require('./language-pack');
const { entries } = require('./zip-entries');

// what the head unit reads: a value inside a comment does not count
const visible = data => data.toString('latin1').replace(/<!--[\s\S]*?-->/g, '');
const values = (text, tag) =>
  [...text.matchAll(new RegExp('<' + tag + '>([^<]*)</' + tag + '>', 'g'))].map(match => match[1].trim());
const png = Buffer.from('89504e470d0a1a0a', 'hex');

function readAttributes(xml, token) {
  const attribute = /\s+([a-zA-Z]\w*)\s*=\s*"([^"<&]*)"/y;
  const end = /\s*(\/?)>/y;
  const attrs = Object.create(null);
  attribute.lastIndex = token.lastIndex;
  for (let pair; (pair = attribute.exec(xml));) {
    if (pair[1] in attrs) return null;
    attrs[pair[1]] = pair[2];
    token.lastIndex = attribute.lastIndex;
  }
  end.lastIndex = token.lastIndex;
  const finish = end.exec(xml);
  if (!finish) return null;
  token.lastIndex = end.lastIndex;
  return { attrs, empty: !!finish[1] };
}

// generated Sport descriptions use element-only XML with ASCII attributes and no entities
function validDescription(data, menu) {
  if (data.length >= 100000) return false;
  const xml = data.toString('latin1').replace(/^<\?xml version="1\.0" encoding="UTF-8"\?>/, '');
  if (/[^\t\n\r -~]/.test(xml)) return false;
  const token = /\s+|<!--(?:[^-]|-(?!-))*-->|<\/([a-zA-Z]\w*)\s*>|<([a-zA-Z]\w*)/y;
  const ids = new Set(), models = new Map(), references = [], stack = [];
  let root = false, app = false, components = 0;
  while (token.lastIndex < xml.length) {
    const match = token.exec(xml);
    if (!match) return false;
    const [, close, tag] = match;
    if (close && stack.pop()?.tag !== close) return false;
    if (!tag) continue;
    const parent = stack.at(-1);
    if (!parent && (root || tag !== 'pluginApps')) return false;
    root = true;
    const element = readAttributes(xml, token);
    if (!element) return false;
    const { attrs, empty } = element;
    if (!empty) stack.push({ tag, properties: new Set() });
    if (tag === 'pluginApp') {
      if (app || parent?.tag !== 'pluginApps' || attrs.text !== menu) return false;
      app = true;
    }
    const model = tag.endsWith('Model');
    const component = parent?.tag === 'components' || tag === 'image';
    if (component && ++components > 240) return false;
    if (model || component || 'id' in attrs) {
      const group = tag === 'property' ? parent.properties : ids;
      if (!/^[1-9]\d*$/.test(attrs.id) || +attrs.id > 0xffffffff || group.has(attrs.id)) return false;
      group.add(attrs.id);
    }
    if (model) models.set(attrs.id, tag);
    if (tag === 'image' && !attrs.model) return false;
    for (const [key, id] of Object.entries(attrs)) {
      if (key === 'model' || key.endsWith('Model')) {
        // an installed picture, or one that the page draws itself
        const kind = tag === 'image' ? ['imageIdModel', 'raImageModel'] : key === 'imageModel' ? 'imageIdModel' :
          // the page writes the title of a popup or takes it from its texts
          tag === 'popupHmiState' ? ['raDataModel', 'textIdModel'] :
          tag === 'entryButton' || key === 'textModel' ? 'textIdModel' : key === 'targetModel' ? 'raIntModel' : null;
        references.push([id, kind]);
      }
    }
  }
  return app && !stack.length && models.size <= 240 &&
    references.every(([id, kind]) => models.has(id) && (!kind || [kind].flat().includes(models.get(id))));
}

// label: the app's name with its article, for errors; etch: its connector id; page: marks of its description;
// menu: its first text; styles: per look the marks and the image ID ranges of its description, the most special first
function sportIdentity({ LIBRARY, MANIFEST, NAME, PREFIX }, { label, etch, page, menu, styles }) {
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

  function validateTexts(data, title) {
    let files;
    try {
      files = entries(data);
    } catch (error) {
      throw new InstallError(TEXTS + ' is damaged: ' + error.message);
    }
    const own = text => text.toString('utf8').includes('\n1=' + title + '\n');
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

  return function validateIdentity(files, words) {
    const binary = files[LIBRARY].toString('latin1');
    if (library.some(mark => !binary.includes(mark))) refuse(LIBRARY);
    const plugin = visible(files[MANIFEST]);
    for (const [tag, expected] of Object.entries(manifest)) {
      const found = values(plugin, tag);
      if (found.length !== 1 || found[0] !== expected) refuse(MANIFEST);
    }
    if (!validDescription(files[XML], menu)) refuse(XML);
    const description = visible(files[XML]);
    if (page.some(mark => !description.includes(mark))) refuse(XML);
    const style = Object.keys(styles).find(name => styles[name].marks.every(mark => description.includes(mark)));
    if (!style) refuse(XML);
    validateTexts(files[TEXTS], translated(words, menu));
    validateImages(files[IMAGES], styles[style].ranges);
    return style;
  };
}

module.exports = { sportIdentity };
