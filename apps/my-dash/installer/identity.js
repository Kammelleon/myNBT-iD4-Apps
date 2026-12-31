// SPDX-License-Identifier: GPL-3.0-only
// distinguish the My BMW page from other Sport pages
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="My BMW"', '</pluginApps>'];
const styles = {
  basic: { marks: ['<imageIdModel id="31" imageId="55000"', '<imageIdModel id="90" imageId="56550"'],
    ranges: [[55000, 56883], [56900, 57023]] },
};
const validateIdentity = sportIdentity(paths, { label: 'a My BMW', etch: '234', page, menu: 'My BMW', styles });

module.exports = { validateIdentity };
