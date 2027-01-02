// SPDX-License-Identifier: GPL-3.0-only
// identity checks for the Oil pressure payload
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Oil pressure"', '</pluginApps>'];
const panel = ['<imageIdModel id="200" imageId="55000"', '<image id="300" model="200">'];
const shared = [[55000, 55007], [55010, 55025], [55030, 55077], [55080, 55095], [55100, 55115]];
const targets = [55400, 55602];
const styles = {
  gauges: { marks: [...panel, '<imageIdModel id="203" imageId="55120"'], ranges: [...shared, [55120, 55239], targets] },
  bars: { marks: [...panel, '<imageIdModel id="203" imageId="55200"'], ranges: [...shared, [55200, 55319], targets] },
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="32" imageId="55001"', '<image id="131" model="31">'],
    ranges: [[55000, 55089]] },
};
const validateIdentity = sportIdentity(paths, { label: 'an Oil pressure', etch: '233', page, menu: 'Oil pressure', styles });

module.exports = { validateIdentity };
