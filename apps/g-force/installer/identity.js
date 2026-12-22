// SPDX-License-Identifier: GPL-3.0-only
// what makes a file the G-Force's own
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="G-Force"', '</pluginApps>'];
const backdrop = ['<imageIdModel id="200" imageId="55000"', '<image id="300" model="200">'];
const styles = {
  basic: { marks: [...backdrop, '<imageIdModel id="202" imageId="55022"'],
    ranges: [[55000, 55212]] },
  gauges: { marks: [...backdrop, '<imageIdModel id="202" imageId="55002"'],
    ranges: [[55000, 55733]] },
  classic: { marks: ['<image id="131" model="31">', '<imageIdModel id="31" imageId="55000"',
    '<imageIdModel id="33" imageId="55021"'],
    ranges: [[55000, 55411]] },
};

const label = 'a G-Force';
const validateIdentity = sportIdentity(paths, { label, etch: '224', page, menu: 'G-Force', styles });

module.exports = { validateIdentity };
