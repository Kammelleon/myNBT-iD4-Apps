// SPDX-License-Identifier: GPL-3.0-only
// manage the shift-light flag with the shared phone-package transport
const { writeFile } = require('node:fs/promises');
const { join } = require('node:path');
const { InstallError } = require('#nbt/errors');
const { PhoneRemote } = require('#nbt/phone/remote');
const { status: phoneStatus } = require('#nbt/phone/status');
const { RT, quote } = require('#nbt/phone/paths');

const FLAG = RT + '/shift-light';
const DEFAULTS = Buffer.from('mode=light\nstart=4800\nstep=400\ncue=6000\nhysteresis=150\nstale_ms=400\n');
const RESTART_NOTE = 'Changes take effect after the next start of the head unit.';

async function installed(nbt) {
  return (await nbt.read('test -f ' + quote(FLAG))).code === 0;
}

async function status(nbt, log = console.log) {
  const present = await installed(nbt);
  log('Shift light ' + (present ? 'flag is installed. ' : 'flag is absent. ') + RESTART_NOTE);
  return { installed: present, flags: { armed: present } };
}

async function install(nbt, _providers, _files, log = console.log, progress = () => {}) {
  progress('framework');
  const phone = await phoneStatus(nbt, () => {});
  if (!phone.flags.armed) {
    throw new InstallError('Install or repair CarPlay or Android Auto first. The phone package supplies nbt_cluster.');
  }
  progress('copy', 0);
  if (!await installed(nbt)) await nbt.put(DEFAULTS, FLAG, '600');
  progress('restart');
  return status(nbt, log);
}

async function uninstall(nbt, log = console.log) {
  await nbt.run('rm -f ' + quote(FLAG));
  return status(nbt, log);
}

async function saveLogs(nbt, directory, log = console.log) {
  const { code, stdout } = await nbt.read("cat '/fs/ram3/nbt-cluster.log'");
  if (code !== 0) throw new InstallError('The cluster log is unavailable.');
  const target = join(directory, 'shift-light.log');
  const lines = stdout.toString('utf8').split(/\r?\n/).filter(line => line.startsWith('[shift] '));
  await writeFile(target, lines.join('\n') + '\n');
  log('Shift light log saved to ' + target);
}

module.exports = {
  fileCount: 1,
  restartNote: RESTART_NOTE,
  remote: transport => new PhoneRemote(transport),
  loadPayload: async () => ({ providers: null, files: null }),
  install,
  uninstall,
  status,
  saveLogs,
};
