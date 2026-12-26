// SPDX-License-Identifier: GPL-3.0-only
// the values the Injectors page reads, in the order of its reader table in reader/files.cpp; none until a diesel's
// table is chosen
const { sportChannels } = require('#nbt/sport-channels');

module.exports = sportChannels(['injector_1', 'injector_2', 'injector_3', 'injector_4', 'injector_5', 'injector_6',
  'battery_sensor', 'cylinder_count', 'battery_charge'], { '12': '' });
