// SPDX-License-Identifier: GPL-3.0-only
// Sport owns a renderer and a diagnostic reader in addition to the HMI files
const { pagePaths } = require('#nbt/page-paths');

const programs = ['nbt_sport', 'sport_panel'];
const SCALES = 'scales.cfg';
const page = pagePaths('BoostSport', '/fs/ram3/boost-sport-page.log', { programs, settings: [SCALES] });
const LOGS = [page.LOG, '/fs/ram3/boost-sport-reader.log', '/fs/ram3/boost-sport-panel.log'];

// managedPath closes over the original MANAGED array
const images = page.NAME + '_ALL_Images.zip';
for (const list of [page.FILES, page.WRITABLE, page.MANAGED]) {
  for (const name of [images, images + '.tmp']) {
    const index = list.indexOf(name);
    if (index >= 0) list.splice(index, 1);
  }
}
// proven: this installation survived a start; active: the panel is being drawn for the first time;
// displayed: one visit drew it for a while
const PROOFS = ['proven', 'proven.tmp', 'displayed', 'displayed.tmp', 'active', 'active.tmp'];
page.FLAGS.push('proven', 'active', 'displayed');
page.MANAGED.push(...PROOFS);
const PAYLOAD = [...page.FILES.filter(name => name !== page.MANIFEST), ...programs, SCALES, page.MANIFEST];

module.exports = { ...page, PAYLOAD, PROOFS, LOGS, SCALES };
