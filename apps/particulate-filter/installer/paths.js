// SPDX-License-Identifier: GPL-3.0-only
// Particulate filter owns its own copy of the diagnostic reader in addition to the HMI files
const { sportPaths } = require('#nbt/sport-page');

module.exports = sportPaths('ParticulateFilter', 'particulate-filter', { channels: true,
  programs: { nbt_dpfreq: ['/fs/ram3/particulate-filter-request\0'] } });
