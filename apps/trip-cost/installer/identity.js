// SPDX-License-Identifier: GPL-3.0-only
// identify the files that belong to Trip Cost
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Trip Cost"', '<imageIdModel id="31" imageId="55000"', '</pluginApps>'];
const styles = {
  basic: { marks: ['<imageIdModel id="42" imageId="55093"'], ranges: [[55000, 55183]] },
};
const validateIdentity = sportIdentity(paths, { label: 'a Trip Cost', etch: '236', page, menu: 'Trip Cost', styles });

module.exports = { validateIdentity };
