// SPDX-License-Identifier: GPL-3.0-only
// Fault codes owns its own copy of the standard reader, a program that reads the fault memory and the titles of the codes
const { sportPaths } = require('#nbt/sport-page');

const TEXTS = 'fault_texts';

module.exports = { ...sportPaths('FaultCodes', 'fault-codes', {
  settings: [TEXTS],
  programs: { nbt_faults: ['/fs/ram3/fault-codes-faults\0'] },
}), TEXTS };
