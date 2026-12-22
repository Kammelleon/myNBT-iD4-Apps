// SPDX-License-Identifier: GPL-3.0-only
// check an existing login without loading apps, resuming removals or taking a lock on the unit
const { InstallError } = require('./errors');
const { HMI, quote } = require('./phone/paths');
const { ascii, split } = require('./phone/status');

const SYSTEM = 'uname -s; uname -m; uname -r';
const HMI_DIRECTORY = 'test -d ' + quote(HMI);

function supported(info) {
  return info.length === 3 && info[0] === 'QNX' && /^x86(pc)?$/.test(info[1]) && /^6\.5(\.\d+)?$/.test(info[2]);
}

async function checkAccess(session) {
  const read = command => session.execute(command, {
    stdin: Buffer.alloc(0), timeout: 10, check: false, maxOutput: 256, strictLimit: true,
  });
  const result = await read(SYSTEM);
  const info = split(ascii(result.stdout));
  if (result.code !== 0 || result.stderr.length || !supported(info)) {
    throw new InstallError('SSH login succeeded, but the system could not be verified as QNX 6.5 x86.');
  }
  const directory = await read(HMI_DIRECTORY);
  if (directory.code !== 0 || directory.stderr.length || directory.stdout.length) {
    throw new InstallError('SSH login succeeded, but the HMI data directory is unavailable.');
  }
  return { system: [info[0], info[2], info[1]].join(' '), hmi: true };
}

module.exports = { checkAccess, supported, SYSTEM, HMI_DIRECTORY };
