// SPDX-License-Identifier: GPL-3.0-only
// the values the Modo Sovietico page reads, in the order of its reader table in reader/files.cpp; only an engine with
// an oil pressure sensor is offered
const { sportChannels } = require('#nbt/sport-channels');

module.exports = sportChannels(['boost_abs', 'boost_target', 'rail_actual', 'rail_target', 'lambda_actual',
  'lambda_target', 'charge_air', 'ambient', 'oil_sensor', 'oil_pressure'], { '12': '' }, { needs: 'oil_pressure' });
