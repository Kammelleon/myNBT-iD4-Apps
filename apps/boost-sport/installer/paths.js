// SPDX-License-Identifier: GPL-3.0-only
// Sport owns a diagnostic reader in addition to the HMI files
const { pagePaths } = require('#nbt/page-paths');

const programs = ['nbt_sport'];
const SCALES = 'scales.cfg';
const page = pagePaths('BoostSport', '/fs/ram3/boost-sport-page.log', { programs, settings: [SCALES] });
const LOGS = [page.LOG, '/fs/ram3/boost-sport-reader.log'];

page.OBSOLETE.push('sport_panel', 'sport_panel.tmp');
page.MANAGED.push(...page.OBSOLETE);
// an interrupted display trial matters only until the first sustained visit
const PROOFS = ['proven', 'proven.tmp', 'displayed', 'displayed.tmp', 'active', 'active.tmp'];
page.FLAGS.push('proven', 'active', 'displayed');
page.MANAGED.push(...PROOFS);
const PAYLOAD = [...page.FILES.filter(name => name !== page.MANIFEST), ...programs, SCALES, page.MANIFEST];

module.exports = { ...page, PAYLOAD, PROOFS, LOGS, SCALES };
