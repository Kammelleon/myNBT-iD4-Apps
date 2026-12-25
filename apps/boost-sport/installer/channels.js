// SPDX-License-Identifier: GPL-3.0-only
// the value Performance reads from the engine, in the order of its reader table in reader/files.cpp
const { sportChannels } = require('#nbt/sport-channels');

module.exports = sportChannels(['oil_sensor'], { '12': '' });
