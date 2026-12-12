// SPDX-License-Identifier: GPL-3.0-only
const { InstallError } = require('./errors');

async function put(run, data, target, mode) {
  const temp = target + '.tmp';
  await run("cat > '" + temp + "'", { stdin: data });
  const { stdout } = await run("cat '" + temp + "'");
  if (!stdout.equals(data)) {
    await run("rm -f '" + temp + "'", { check: false });
    throw new InstallError('Read-back mismatch: ' + target);
  }
  await run("chmod " + mode + " '" + temp + "' && mv '" + temp + "' '" + target + "'");
}

module.exports = { put };
