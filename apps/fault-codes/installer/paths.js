// SPDX-License-Identifier: GPL-3.0-only
// managed files for the fault memory page and its reader
const { pagePaths } = require('#nbt/page-paths');

const READER = 'nbt_faults';
const TEXTS = 'dtc-texts.txt';
const page = pagePaths('FaultCodes', '/fs/ram3/fault-codes-page.log', {
  programs: [READER], data: [TEXTS],
});

module.exports = { ...page, READER, TEXTS };
