// SPDX-License-Identifier: GPL-3.0-only
// check head unit compatibility before copying the package
const { InstallError } = require('#nbt/errors');
const { HMI, RT, PLUGIN, quote } = require('./paths');
const { ascii, strip, split } = require('./status');

const checks = [
  ['-d', HMI, 'HMI data directory ' + HMI, true],
  ['-x', '/opt/mm/bin/NmeCmdLine', 'Cinemo NmeCmdLine (video decoder)', true],
  ['-f', '/opt/mm/lib/cinemo/cinemo_classes.xml', 'Cinemo configuration', true],
  ['-f', '/opt/sys/lib/libsys_dsi_colibry.so.3', 'DSI library (iDrive controller)', false],
  ['-e', '/dev/DisplayManager:0', 'DisplayManager', false],
];

async function refuseOldPackage(nbt) {
  if ((await nbt.read(`test -f '${RT}/iap.sh'`)).code !== 0) return;
  // next to slots, which a later version made, the file is a leftover
  if ((await nbt.read(`test -d '${RT}/slot-a' -o -d '${RT}/slot-b'`)).code === 0) return;
  const { stdout } = await nbt.read(`cat '${RT}/VERSION'`);
  const version = strip(ascii(stdout)) || '?';
  throw new InstallError(`The head unit has a package of 2026.11.28 or older (${version}). ` +
    'This package has other files and another menu place: please click "Uninstall" first, restart the NBT and ' +
    'then click "Install / Update" again. Nothing was written.');
}

async function preflight(nbt, log) {
  const { stdout, code } = await nbt.read('uname -s; uname -m; uname -r');
  const info = split(ascii(stdout));
  log('System: ' + info.join(' '));
  if (code !== 0 || info.length !== 3 || info[0] !== 'QNX' ||
      !/^x86(pc)?$/.test(info[1]) || !/^6\.5(\.\d+)?$/.test(info[2])) {
    throw new InstallError('Only QNX 6.5 x86 is supported. Found ' + info.join(' ') + '.');
  }
  for (const [kind, path, what, required] of checks) {
    const ok = (await nbt.read(`test ${kind} ${quote(path)}`)).code === 0;
    log((ok ? '  ok      ' : required ? '  MISSING ' : '  warning ') + what);
    if (required && !ok) {
      throw new InstallError(`Unsupported head unit: ${what} not found. Only the original NBT is supported.`);
    }
  }
  const aad = await nbt.read('test -d /opt/hmi/ID5/data/ro/Plugins/NbtAad -o -d ' + HMI + '/Plugins/NbtAad');
  if (aad.code === 0) throw new InstallError('Remove NbtAad before installing the phone package.');
  if (aad.code !== 1) throw new InstallError('Cannot check for NbtAad.');
}

async function prepare(nbt) {
  const probe = quote(RT + '/.write-test');
  await nbt.run(`mkdir -p ${quote(RT)} ${quote(PLUGIN)}`);
  if ((await nbt.run(`touch ${probe} && rm -f ${probe}`, { check: false })).code !== 0) {
    throw new InstallError('The HMI data directory is read-only.');
  }
}

module.exports = { refuseOldPackage, preflight, prepare };
