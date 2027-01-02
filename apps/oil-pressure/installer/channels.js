// SPDX-License-Identifier: GPL-3.0-only
// the values the Oil pressure page reads, in the order of its reader table in reader/files.cpp; only an engine with a
// pressure sensor is offered
const { sportChannels } = require('#nbt/sport-channels');

module.exports = sportChannels(['oil_pressure', 'ambient', 'oil_sensor', 'oil_pressure_target'], { '12': '' }, { needs: 'oil_pressure' });
