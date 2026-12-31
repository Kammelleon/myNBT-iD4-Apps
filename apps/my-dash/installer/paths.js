// SPDX-License-Identifier: GPL-3.0-only
// My BMW's own plugin, reader, switching program and log paths
const { sportPaths } = require('#nbt/sport-page');

module.exports = sportPaths('MyDash', 'my-dash', { channels: true,
  programs: { nbt_switch: ['/fs/ram3/my-dash-outcome\0'] } });
