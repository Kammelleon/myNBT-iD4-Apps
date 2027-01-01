// SPDX-License-Identifier: GPL-3.0-only
// Trip Cost page files, the fuel price, the tank size and the program that asks the cluster for the trip distance
const { sportPaths } = require('#nbt/sport-page');
const price = require('#nbt/price-setting');
const tank = require('#nbt/tank-setting');

// without a choice the page learns the size from the fuel gauge and keeps it in a file of its own
const size = { ...tank, FIELD: { ...tank.FIELD,
  options: [{ value: '', label: 'Automatic (from the fuel gauge)' }, ...tank.FIELD.options.slice(1)],
  tip: 'Automatic takes the highest level the page has seen, so open it once after filling up.' } };

const paths = sportPaths('TripCost', 'trip-cost', {
  reader: false, choices: [price, size], programs: { nbt_trip: ['/fs/ram3/trip-cost-distance\0'] },
});
paths.MANAGED.push('fullest', 'fullest.tmp');

module.exports = paths;
