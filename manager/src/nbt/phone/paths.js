// SPDX-License-Identifier: GPL-3.0-only
// paths shared by the phone installer and loader
const HMI = '/var/opt/hmi/data/rw';
const RT = HMI + '/NbtAndroidAutoRT';
const PLUGIN = HMI + '/Plugins/NbtAndroidAuto';
const SLOT_FILE = RT + '/slot';
const SLOT_INFO = '/fs/ram3/nbt-aa-slot-info';
// boot.sh's restart guard, this start: blocked when the service stays off
const GUARD_RAM = '/fs/ram3/nbt-aa-guard';
const SLOT_LINK = '/fs/ram3/nbt-aa-slot';
const SLOT_LOADED = '/fs/ram3/nbt-aa-loaded';
const MARK = 'unproven';
const LOCK = 'installing';
const RECORDS = ['state', 'keyoff', 'retry', MARK, 'proven'];
const MAIN = 'libNbtAndroidAutoMain.so';
// without these the loader has nothing to start; a package may bring any further program of its own
const REQUIRED = [MAIN, 'NbtAndroidAuto.xml', 'NbtAndroidAuto_ALL_Texts.zip',
  'NbtAndroidAuto_ALL_Images.zip', 'boot.sh', 'native_service'];
const quote = value => "'" + value.replaceAll("'", "'\\''") + "'";

module.exports = { HMI, RT, PLUGIN, SLOT_FILE, SLOT_INFO, GUARD_RAM, SLOT_LINK, SLOT_LOADED, MARK, LOCK, RECORDS,
  MAIN, REQUIRED, quote };
