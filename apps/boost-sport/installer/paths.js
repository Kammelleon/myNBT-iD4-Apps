// SPDX-License-Identifier: GPL-3.0-only
// Performance page files and gauge scales
const { sportPaths } = require('#nbt/sport-page');

const SCALES = 'scales.cfg';
const obsolete = ['sport_panel', 'sport_panel.tmp'];
const page = sportPaths('BoostSport', 'boost-sport', { settings: [SCALES], obsolete, reader: false });

module.exports = { ...page, SCALES };
