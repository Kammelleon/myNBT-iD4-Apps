// SPDX-License-Identifier: GPL-3.0-only
// distinguish the xDrive status page from other Sport pages
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="xDrive"', '</pluginApps>'];
const styles = {
  basic: { marks: ['<imageIdModel id="200" imageId="55000"', '<image id="300" model="200">'], ranges: [[55000, 55002]] },
};
const validateIdentity = sportIdentity(paths, { label: 'an xDrive', etch: '227', page, menu: 'xDrive', styles });

module.exports = { validateIdentity };
