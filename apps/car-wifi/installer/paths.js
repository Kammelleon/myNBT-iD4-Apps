// SPDX-License-Identifier: GPL-3.0-only
// the Car Wi-Fi page's own files; it asks no control unit, so it has no reader
const { sportPaths } = require('#nbt/sport-page');

module.exports = sportPaths('CarWifi', 'car-wifi', { reader: false });
