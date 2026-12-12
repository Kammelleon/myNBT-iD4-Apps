// SPDX-License-Identifier: GPL-3.0-only
// paths shared by the phone installer and loader
const HMI = '/var/opt/hmi/data/rw';
const RT = HMI + '/NbtAndroidAutoRT';
const PLUGIN = HMI + '/Plugins/NbtAndroidAuto';
const SLOT_FILE = RT + '/slot';
const SLOT_INFO = '/fs/ram3/nbt-aa-slot-info';
const SLOT_LINK = '/fs/ram3/nbt-aa-slot';
const SLOT_LOADED = '/fs/ram3/nbt-aa-loaded';
const MARK = 'unproven';
const LOCK = 'installing';
const RECORDS = ['state', 'keyoff', 'retry', MARK, 'proven'];
const quote = value => "'" + value.replaceAll("'", "'\\''") + "'";

module.exports = { HMI, RT, PLUGIN, SLOT_FILE, SLOT_INFO, SLOT_LINK, SLOT_LOADED, MARK, LOCK, RECORDS, quote };
