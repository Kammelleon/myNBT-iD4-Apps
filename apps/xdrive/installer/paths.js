// SPDX-License-Identifier: GPL-3.0-only
// xDrive's own plugin, reader, switching program and log paths
const { sportPaths } = require('#nbt/sport-page');

module.exports = sportPaths('XDrive', 'xdrive', { programs: { nbt_xdrive: ['/fs/ram3/xdrive-outcome\0'] } });
