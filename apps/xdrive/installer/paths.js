// SPDX-License-Identifier: GPL-3.0-only
// xDrive's own plugin, reader, switching program and log paths
const { sportPaths } = require('#nbt/sport-page');
const car = require('#nbt/car-setting');

module.exports = sportPaths('XDrive', 'xdrive', { choices: [car],
  programs: { nbt_xdrive: ['/fs/ram3/xdrive-outcome\0'] } });
