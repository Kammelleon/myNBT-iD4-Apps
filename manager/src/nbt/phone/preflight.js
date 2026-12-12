// SPDX-License-Identifier: GPL-3.0-only
// check head unit compatibility before copying the package
const { InstallError } = require('#nbt/errors');
const { HMI, RT, PLUGIN, quote } = require('./paths');
const { ascii } = require('./status');

const checks = [
  ['-d', HMI, 'HMI data directory ' + HMI, true],
  ['-x', '/opt/mm/bin/NmeCmdLine', 'Cinemo NmeCmdLine (video decoder)', true],
  ['-f', '/opt/mm/lib/cinemo/cinemo_classes.xml', 'Cinemo configuration', true],
  ['-f', '/opt/sys/lib/libsys_dsi_colibry.so.3', 'DSI library (iDrive controller)', false],
  ['-e', '/dev/DisplayManager:0', 'DisplayManager', false],
];

async function refuseOldPackage(nbt) {
  if ((await nbt.read(`test -f '${RT}/iap.sh'`)).code !== 0) return;
  const { stdout } = await nbt.read(`cat '${RT}/VERSION'`);
  const version = ascii(stdout).trim() || '?';
  throw new InstallError(`The head unit has a package of 2026.11.28 or older (${version}). ` +
    'This package has other files and another menu place: please click "Uninstall" first, restart the NBT and ' +
    'then click "Install / Update" again. Nothing was written.');
}

async function preflight(nbt, log) {
  const { stdout } = await nbt.read('uname -s; uname -m; uname -r');
  const info = stdout.toString().trim().split(/\s+/);
  log('System: ' + info.join(' '));
  if (info[0] !== 'QNX') throw new InstallError(`This is not a QNX head unit (uname: ${info.join(' ')}).`);
  for (const [kind, path, what, required] of checks) {
    const ok = (await nbt.read(`test ${kind} ${quote(path)}`)).code === 0;
    log((ok ? '  ok      ' : required ? '  MISSING ' : '  warning ') + what);
    if (required && !ok) {
      throw new InstallError(`Unsupported head unit: ${what} not found. Only the original NBT is supported.`);
    }
  }
  const aad = await nbt.read('test -d /opt/hmi/ID5/data/ro/Plugins/NbtAad -o -d ' + HMI + '/Plugins/NbtAad');
  if (aad.code === 0) log('  warning another Android Auto solution (NbtAad) is installed - do not run both at once');
  const probe = quote(RT + '/.write-test');
  await nbt.run(`mkdir -p ${quote(RT)} ${quote(PLUGIN)}`);
  if ((await nbt.run(`touch ${probe} && rm -f ${probe}`, { check: false })).code !== 0) {
    throw new InstallError('The HMI data directory is read-only.');
  }
}

module.exports = { refuseOldPackage, preflight };
