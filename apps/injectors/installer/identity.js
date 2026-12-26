// SPDX-License-Identifier: GPL-3.0-only
// identity checks for the Injectors payload
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const menu = 'Injectors and battery';
const page = ['<pluginApps>', 'text="' + menu + '"', '</pluginApps>'];
const styles = {
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="31" imageId="55000"', '<image id="131" model="31">'],
    ranges: [[55000, 55243]] },
};

const validateIdentity = sportIdentity(paths, { label: 'an Injectors', etch: '229', page, menu, styles });

module.exports = { validateIdentity };
