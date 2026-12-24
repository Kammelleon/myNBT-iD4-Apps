// SPDX-License-Identifier: GPL-3.0-only
// Trip and Fuel page files and the program that asks the cluster for the trip distance
const { sportPaths } = require('#nbt/sport-page');

module.exports = sportPaths('TripAndFuel', 'trip-and-fuel', {
  reader: false, programs: { nbt_trip: ['/fs/ram3/trip-and-fuel-distance\0'] },
});
