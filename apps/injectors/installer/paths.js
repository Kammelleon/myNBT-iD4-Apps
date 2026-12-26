// SPDX-License-Identifier: GPL-3.0-only
// Injectors owns its own copy of the diagnostic reader in addition to the HMI files
const { sportPaths } = require('#nbt/sport-page');

module.exports = sportPaths('Injectors', 'injectors', { channels: true });
