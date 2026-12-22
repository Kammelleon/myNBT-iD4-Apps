// SPDX-License-Identifier: GPL-3.0-only
// what makes a file the Acceleration Timer's own
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Acceleration"', '</pluginApps>'];
const backdrop = ['<imageIdModel id="200" imageId="55600"', '<image id="300" model="200">'];
const styles = {
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="31" imageId="55000"',
    '<image id="131" model="31">', '<imageIdModel id="43" imageId="55076"'], ranges: [[55000, 55078]] },
  basic: { marks: [...backdrop, '<imageIdModel id="201" imageId="55602"'],
    ranges: [[55001, 55012], [55017, 55028], [55100, 55141], [55600, 55600], [55602, 55976], [55980, 55993]] },
  gauges: { marks: [...backdrop, '<imageIdModel id="209" imageId="55612"'],
    ranges: [[55600, 55820]] },
  bars: { marks: [...backdrop, '<imageIdModel id="202" imageId="55604"'],
    ranges: [[55600, 55830]] },
};

const label = 'an Acceleration Timer';
const validateIdentity = sportIdentity(paths, { label, etch: '217', page, menu: 'Acceleration', styles });

module.exports = { validateIdentity };
