// SPDX-License-Identifier: GPL-3.0-only
// distinguish the Car Wi-Fi page from other Sport pages
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Car Wi-Fi"', '</pluginApps>'];
const styles = {
  basic: { marks: ['<imageIdModel id="31" imageId="55000"', '<raImageModel id="32"', '<raDataModel id="40"'], ranges: [[55000, 55000]] },
};
const validateIdentity = sportIdentity(paths, { label: 'a Car Wi-Fi', etch: '235', page, menu: 'Car Wi-Fi', styles });

module.exports = { validateIdentity };
