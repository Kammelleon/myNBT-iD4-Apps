// SPDX-License-Identifier: GPL-3.0-only
// identity checks for the Temperatures payload
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Temperatures"', '</pluginApps>'];
const panel = ['<imageIdModel id="200" imageId="55000"', '<image id="300" model="200">'];
// the pages for a manual gearbox, which have backdrops of their own
const manual = ['<imageIdModel id="200" imageId="55500"', panel[1]];
const styles = {
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="31" imageId="55000"', '<image id="131" model="31">',
    '<imageIdModel id="34" imageId="55001"'], ranges: [[55000, 55065]] },
  basic: { marks: [...panel, '<imageIdModel id="202" imageId="55012"'],
    ranges: [[55000, 55356]] },
  gauges: { marks: [...panel, '<imageIdModel id="202" imageId="55004"'],
    ranges: [[55000, 55173]] },
  bars: { marks: [...panel, '<imageIdModel id="202" imageId="55010"'],
    ranges: [[55000, 55003], [55010, 55097], [55100, 55141], [55150, 55191]] },
  'classic-manual': { marks: ['<hmiState id="10"', '<imageIdModel id="31" imageId="55500"',
    '<image id="131" model="31">', '<imageIdModel id="34" imageId="55501"'], ranges: [[55500, 55565]] },
  'basic-manual': { marks: [...manual, '<imageIdModel id="202" imageId="55012"'],
    ranges: [[55001, 55012], [55037, 55167], [55199, 55211], [55229, 55351], [55355, 55356], [55500, 55503]] },
  'gauges-manual': { marks: [...manual, '<imageIdModel id="202" imageId="55004"'],
    ranges: [[55004, 55051], [55084, 55119], [55144, 55173], [55500, 55503]] },
  'bars-manual': { marks: [...manual, '<imageIdModel id="202" imageId="55010"'],
    ranges: [[55010, 55057], [55100, 55141], [55174, 55191], [55500, 55503]] },
};

const label = 'a Temperatures';
const validateIdentity = sportIdentity(paths, { label, etch: '225', page, menu: 'Temperatures', styles });

module.exports = { validateIdentity };
