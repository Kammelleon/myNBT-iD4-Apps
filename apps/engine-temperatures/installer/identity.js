// SPDX-License-Identifier: GPL-3.0-only
// identity checks for the Temperatures payload
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Temperatures"', '</pluginApps>'];
const panel = ['<imageIdModel id="200" imageId="55000"', '<image id="300" model="200">'];
const styles = {
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="31" imageId="55000"', '<image id="131" model="31">',
    '<imageIdModel id="34" imageId="55001"'], ranges: [[55000, 55065]] },
  basic: { marks: [...panel, '<imageIdModel id="202" imageId="55012"'],
    ranges: [[55000, 55354]] },
  gauges: { marks: [...panel, '<imageIdModel id="202" imageId="55004"'],
    ranges: [[55000, 55171]] },
  bars: { marks: [...panel, '<imageIdModel id="202" imageId="55010"'],
    ranges: [[55000, 55003], [55010, 55097], [55100, 55141], [55150, 55177]] },
};

const label = 'a Temperatures';
const validateIdentity = sportIdentity(paths, { label, etch: '225', page, menu: 'Temperatures', styles });

module.exports = { validateIdentity };
