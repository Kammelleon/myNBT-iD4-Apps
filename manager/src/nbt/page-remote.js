// SPDX-License-Identifier: GPL-3.0-only
const { posixCksum } = require('#nbt/cksum');
const { InstallError } = require('#nbt/errors');
const { put } = require('#nbt/put');
const EMPTY = Buffer.alloc(0);
const MAX_LIBRARY_BYTES = 64 * 1024 * 1024;

class PageRemote {
  constructor(transport, paths, allowed) {
    this.paths = paths;
    this.allowed = allowed;
    this.transport = transport;
  }

  async run(command, { stdin = EMPTY, timeout = 120, check = true, maxOutput } = {}) {
    if (!this.allowed(command)) throw new InstallError('Command outside the ' + this.paths.NAME + ' scope: ' + command);
    return this.transport.execute(command, { stdin, timeout, check, maxOutput });
  }

  async exists(path, kind = '-e') {
    const { code } = await this.run('test ' + kind + " '" + path + "'", { check: false });
    if (code !== 0 && code !== 1) throw new InstallError('Could not test ' + path + ': exit ' + code);
    return code === 0;
  }

  async directoryExists() {
    if (await this.exists(this.paths.DIRECTORY, '-L')) throw new InstallError('Page directory is a symbolic link');
    const present = await this.exists(this.paths.DIRECTORY);
    if (present && !await this.exists(this.paths.DIRECTORY, '-d')) throw new InstallError('Page path is not a directory');
    return present;
  }

  // a restart the user asks for is no failed start, also in the two minutes a new page needs to prove itself. A mark
  // from an earlier start stays: that start did fail. Returns how to put the mark back, or nothing
  async forgiveStart() {
    const attempt = this.paths.managedPath('attempt');
    if (!await this.directoryExists() || await this.exists(this.paths.managedPath('disabled')) ||
        !await this.exists(attempt) || !/load: attempt recorded/.test((await this.readLog())?.toString('latin1'))) return null;
    await this.remove('attempt');
    return () => this.run("touch '" + attempt + "'");
  }

  async validateFiles() {
    for (const name of this.paths.MANAGED) {
      const path = this.paths.managedPath(name);
      if (await this.exists(path, '-L') || (await this.exists(path) && !await this.exists(path, '-f'))) {
        throw new InstallError('Expected a regular page file: ' + path);
      }
    }
  }

  // the head unit has no rmdir: list the folder and remove it only when nothing is left in it
  async removeDirectory() {
    const { stdout } = await this.run("ls -a '" + this.paths.DIRECTORY + "'");
    // QNX has no option that leaves out the folder itself and its parent
    const left = stdout.toString('latin1').split(/\r?\n/).filter(name => name && name !== '.' && name !== '..');
    if (left.length) throw new InstallError('Unknown files left in ' + this.paths.DIRECTORY + ': ' + left.join(', '));
    await this.run("rm -r '" + this.paths.DIRECTORY + "'");
  }

  remove(name) {
    return this.run("rm -f '" + this.paths.managedPath(name) + "'");
  }

  async write(name, data) {
    await this.remove(name + '.tmp');
    const mode = this.paths.EXECUTABLE.includes(name) ? '0755' : '0644';
    await put((command, options) => this.run(command, options), data, this.paths.managedPath(name), mode);
  }

  async frameworkLibrary(name) {
    const path = this.paths.FRAMEWORK[name];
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

  // read-only, and only for the app's own payload files, so it needs no entry in the command scope
  async payloadChecksum(name) {
    if (!this.paths.PAYLOAD.includes(name)) throw new InstallError('Not a payload file: ' + name);
    const path = this.paths.managedPath(name);
    const { code, stdout } = await this.transport.execute("cksum '" + path + "'", { stdin: EMPTY, timeout: 60, check: false });
    const match = code === 0 && /^\s*(\d+)\s+(\d+)\s+(\S+)\s*$/.exec(stdout.toString('latin1'));
    return match && match[3] === path ? { crc: Number(match[1]), size: Number(match[2]) } : null;
  }

  // a small setting in the app's folder; a link in its place is not followed
  async readSetting(name) {
    const path = this.paths.managedPath(name);
    const linked = await this.exists(path, '-L');
    return linked || !await this.exists(path, '-f') ? null : this.readLog(path);
  }

  async readLog(path = this.paths.LOG) {
    const { code, stdout } = await this.run("cat '" + path + "'", { check: false });
    return code === 0 ? stdout : null;
  }
}

module.exports = { PageRemote };
