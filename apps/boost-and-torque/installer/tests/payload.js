// SPDX-License-Identifier: GPL-3.0-only
// minimal descriptions and image databases for the Boost packages
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { fakePayload } = require('#tools/fake-payload');
const { zip } = require('#tools/fake-sport');

const panels = {
  basic: { models: [[33, 55000], [35, 55100], [36, 55100]], ranges: [[55000, 55040], [55100, 55140]] },
  gauges: { models: [[33, 55004], [61, 55120]], ranges: [[55000, 55111], [55120, 55231]] },
  bars: { models: [[33, 55010]], ranges: [[55000, 55007], [55010, 55137], [55140, 55187]] },
  classic: { models: [[33, 55001], [49, 55100]], ranges: [[55000, 55065], [55100, 55165]] },
};

async function boostPayload(directory, style = 'basic') {
  await fakePayload(directory);
  const { models, ranges } = panels[style];
  const images = {};
  for (const [first, last] of ranges) {
    for (let id = first; id <= last; ++id) images[id + '.png'] = Buffer.from('89504e470d0a1a0a', 'hex');
  }
  await fs.writeFile(join(directory, 'BoostAndTorque_ALL_Images.zip'), zip(images));
  const image = style === 'basic' ? 100 : 131;
  const xml = '<pluginApps><pluginApp text="Boost"><imageIdModel id="31" imageId="55000"/>' +
    models.map(([id, value]) => `<imageIdModel id="${id}" imageId="${value}"/>`).join('') +
    (style === 'basic' ? '<raDataModel id="32"/>' : '') +
    (style === 'classic' ? '<raDataModel id="67"/>' : '') +
    `<hmiState text="Boost and Torque"><image id="${image}" model="31"></image></hmiState></pluginApp></pluginApps>`;
  await fs.writeFile(join(directory, 'BoostAndTorque.xml'), xml);
}

module.exports = { boostPayload };
