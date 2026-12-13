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
// the files python-installer/make_payload.py can put into a slot and into the runtime folder
const SLOT_FILES = ['NbtAndroidAuto.xml', 'NbtAndroidAuto_ALL_Images.zip', 'NbtAndroidAuto_ALL_Texts.zip', 'a2i-shim.sh',
  'accessory_window', 'boot.sh', 'ca.pem', 'cert.pem', 'decode_runner', 'fifo_http', 'gpu-watch.sh', 'key.pem',
  'libNbtAndroidAutoMain.so', 'libnbt_a2i_shim.so', 'native_service', 'nbt_carplay', 'nbt_cluster', 'nbt_decoder',
  'nbt_hmi_peek', 'nbt_hwvideo', 'nbt_knob', 'nbt_reset', 'oneplus_native', 'restart.sh'];
const RT_FILES = ['carplay.oem-icon.png'];
// every package holds make_payload.py's fixed file list, and both apps need CarPlay and the decoder
const REQUIRED = ['native_service', 'oneplus_native', 'nbt_knob', 'nbt_hwvideo', 'decode_runner', 'nbt_cluster',
  'accessory_window', 'fifo_http', 'cert.pem', 'key.pem', 'ca.pem', 'boot.sh', 'restart.sh', 'gpu-watch.sh',
  'a2i-shim.sh', 'libNbtAndroidAutoMain.so', 'NbtAndroidAuto.xml', 'NbtAndroidAuto_ALL_Texts.zip',
  'NbtAndroidAuto_ALL_Images.zip', 'nbt_carplay', 'nbt_decoder'];
const quote = value => "'" + value.replaceAll("'", "'\\''") + "'";

module.exports = { HMI, RT, PLUGIN, SLOT_FILE, SLOT_INFO, GUARD_RAM, SLOT_LINK, SLOT_LOADED, MARK, LOCK, RECORDS, SLOT_FILES,
  RT_FILES, REQUIRED, quote };
