// SPDX-License-Identifier: GPL-3.0-only
// dispatch checked phone package commands
const { InstallError } = require('#nbt/errors');
const { put } = require('#nbt/put');
const { refused, readsOnly } = require('./command-safety');

const EMPTY = Buffer.alloc(0);

class PhoneRemote {
  constructor(transport) {
    this.transport = transport;
  }

  async run(command, { stdin = EMPTY, timeout = 120, check = true } = {}) {
    const problem = refused(command);
    if (problem) throw new InstallError(`Refused, nothing of it sent to the head unit (${problem}): ${command}`);
    const result = await this.transport.execute(command, { stdin, timeout, check });
    if (check && result.code !== 0) {
      const { code, stderr, stdout } = result;
      throw new InstallError(`Command failed (${code}): ${command}\n${stderr.length ? stderr : stdout}`);
    }
    return result;
  }

  read(command) {
    if (!readsOnly(command)) throw new InstallError('Expected a read-only command: ' + command);
    return this.run(command, { check: false });
  }

  put(data, target, mode) {
    return put(this.run.bind(this), data, target, mode);
  }
}

module.exports = { PhoneRemote };
