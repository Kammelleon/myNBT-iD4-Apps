// SPDX-License-Identifier: GPL-3.0-only
// identify the files that belong to Trip and Fuel
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Trip and Fuel"', '<imageIdModel id="31" imageId="55000"',
  '<image id="131" model="31">', '</pluginApps>'];
const styles = {
  basic: { marks: ['<imageIdModel id="36" imageId="55094"'],
    ranges: [[55000, 55998], [56000, 56082], [57000, 57032]] },
  gauges: { marks: ['<imageIdModel id="33" imageId="55004"'],
    ranges: [[55000, 55310]] },
  bars: { marks: ['<imageIdModel id="33" imageId="55140"'],
    ranges: [[55000, 55002], [55010, 55057], [55060, 55123], [55130, 55166], [55170, 55367]] },
  classic: { marks: ['<imageIdModel id="33" imageId="55001"'],
    ranges: [[55000, 55065]] },
};

const label = 'a Trip and Fuel';
const validateIdentity = sportIdentity(paths, { label, etch: '223', page, menu: 'Trip and Fuel', styles });

module.exports = { validateIdentity };
