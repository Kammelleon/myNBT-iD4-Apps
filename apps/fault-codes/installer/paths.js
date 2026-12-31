// SPDX-License-Identifier: GPL-3.0-only
// managed files for the fault memory page and its reader
const { pagePaths } = require('#nbt/page-paths');
const car = require('#nbt/car-setting');

const READER = 'nbt_faults';
const TEXTS = 'dtc-texts.txt';
const page = pagePaths('FaultCodes', 'fault-codes', { programs: [READER], data: [TEXTS] });
// an installation proves its start once
const PROOFS = ['proven', 'proven.tmp'];
// the control units this car has, written by the reader
const UNITS = ['units', 'units.tmp'];
page.FLAGS.push('proven');
page.MANAGED.push(...PROOFS, ...UNITS);
page.WRITABLE.push(car.FILE);
page.MANAGED.push(car.FILE, car.FILE + '.tmp');

module.exports = { ...page, PROOFS, READER, TEXTS };
