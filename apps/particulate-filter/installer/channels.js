// SPDX-License-Identifier: GPL-3.0-only
// the values the Particulate filter page reads, in the order of its reader table in reader/files.cpp; none until a
// diesel's table is chosen
const { sportChannels } = require('#nbt/sport-channels');

module.exports = sportChannels(['regen_mode', 'regen_lock', 'soot', 'exhaust', 'filter_drop', 'regen_distance',
  'regen_average', 'regen_count', 'regen_mark1', 'regen_mark2', 'regen_mark3', 'regen_mark4', 'regen_mark5'],
{ '12': '' }, { maxBytes: 4, also: ['12 5372 0 1 1 0 0', '12 44BB 0 1 1 0 0', '12 0404 0 1 1 0 0'] });
