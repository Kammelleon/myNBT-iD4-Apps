// SPDX-License-Identifier: GPL-3.0-only
const { posixCksum } = require('#nbt/cksum');
const { InstallError } = require('#nbt/errors');
const { put } = require('#nbt/put');
const { DIRECTORY, EXECUTABLE, FRAMEWORK, LOG, MANAGED, SPEED, managedPath, readerCommand } = require('./paths');
const allowed = require('./whitelist');

const EMPTY = Buffer.alloc(0);
const MAX_LIBRARY_BYTES = 64 * 1024 * 1024;

class BoostAndTorqueNbt {
  constructor(transport) {
    this.transport = transport;
  }

  async run(command, { stdin = EMPTY, timeout = 120, check = true, maxOutput } = {}) {
    if (!allowed(command)) throw new InstallError('Command outside the boost and torque scope: ' + command);
    return this.transport.execute(command, { stdin, timeout, check, maxOutput });
  }

  async exists(path, kind = '-e') {
    const { code } = await this.run('test ' + kind + " '" + path + "'", { check: false });
    if (code !== 0 && code !== 1) throw new InstallError('Could not test ' + path + ': exit ' + code);
    return code === 0;
  }

  async directoryExists() {
    if (await this.exists(DIRECTORY, '-L')) throw new InstallError('Page directory is a symbolic link');
    const present = await this.exists(DIRECTORY);
    if (present && !await this.exists(DIRECTORY, '-d')) throw new InstallError('Page path is not a directory');
    return present;
  }

  async validateFiles() {
    for (const name of MANAGED) {
      const path = managedPath(name);
      if (await this.exists(path, '-L') || (await this.exists(path) && !await this.exists(path, '-f'))) {
        throw new InstallError('Expected a regular page file: ' + path);
      }
    }
  }

  remove(name) {
    return this.run("rm -f '" + managedPath(name) + "'");
  }

  async write(name, data) {
    await this.remove(name + '.tmp');
    const mode = EXECUTABLE.includes(name) ? '0755' : '0644';
    await put((command, options) => this.run(command, options), data, managedPath(name), mode);
  }

  async frameworkLibrary(name) {
    const path = FRAMEWORK[name];
    const { stdout } = await this.run("cksum '" + path + "'");
    const match = /^\s*([+-]?\d+)\s+([+-]?\d+)\s+(\S+)\s*$/.exec(stdout.toString('latin1'));
    const size = Number(match?.[2]);
    if (match?.[3] !== path || !(size > 0 && size <= MAX_LIBRARY_BYTES)) {
      throw new InstallError('Invalid checksum for ' + path);
    }
    const crc = Number(match[1]);
    for (let attempt = 0; attempt < 3; attempt += 1) {
      const { stdout: data } = await this.run("cat '" + path + "'", { timeout: 300, maxOutput: MAX_LIBRARY_BYTES });
      if (data.length === size && posixCksum(data) === crc) return data;
    }
    throw new InstallError('Could not read framework library completely: ' + path);
  }

  async readLog(path = LOG) {
    const { code, stdout } = await this.run("cat '" + path + "'", { check: false });
    return code === 0 ? stdout : null;
  }

  async readRecord(path) {
    const data = await this.readLog(path);
    return data?.toString('latin1').replace(/[\x80-\xff]/g, '\ufffd').trim() ?? null;
  }

  runReader(seconds) {
    return this.run(readerCommand(seconds), { timeout: seconds == null ? 60 : seconds + 60, check: false });
  }

  async readSpeed() {
    const path = managedPath(SPEED);
    if (await this.exists(path, '-L') || !await this.exists(path, '-f')) return null;
    return this.readLog(path);
  }
}

module.exports = { BoostAndTorqueNbt };
