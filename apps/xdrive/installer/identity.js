// SPDX-License-Identifier: GPL-3.0-only
// distinguish the xDrive status page from other Sport pages
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');
const { CARS } = require('#nbt/car-setting');

const page = ['<pluginApps>', 'text="xDrive"', '</pluginApps>'];
const styles = {
  basic: { marks: ['<imageIdModel id="200" imageId="55', '<image id="300" model="200">'], ranges: [[55000, 54999 + 3 * CARS.length]] },
};
const validateIdentity = sportIdentity(paths, { label: 'an xDrive', etch: '227', page, menu: 'xDrive', styles });

module.exports = { validateIdentity };
