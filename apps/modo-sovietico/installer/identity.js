// SPDX-License-Identifier: GPL-3.0-only
// identify Modo Sovietico files before installation
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Modo Sovietico"', '<imageIdModel id="31" imageId="55000"',
  '<image id="131" model="31">', '</pluginApps>'];
// backdrops, numbers and bars of the drawn styles; each has its own images of the oil pressure's scale
const shared = [[55000, 55007], [55080, 55128], [55130, 55178], [55200, 55446], [55450, 55667], [55670, 55887],
  [55900, 55936], [55980, 56081], [56090, 56127], [56130, 56166], [56210, 56214]];
const styles = {
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="32" imageId="55111"'], ranges: [[55000, 55222]] },
  basic: { marks: ['<imageIdModel id="34" imageId="56300"'], ranges: [...shared, [56170, 56206], [56300, 56363]] },
  gauges: { marks: ['<imageIdModel id="34" imageId="56400"'], ranges: [...shared, [56400, 56463]] },
  bars: { marks: ['<imageIdModel id="34" imageId="56500"'], ranges: [...shared, [56500, 56563]] },
};

const label = 'a Modo Sovietico';
const validateIdentity = sportIdentity(paths, { label, etch: '237', page, menu: 'Modo Sovietico', styles });

module.exports = { validateIdentity };
