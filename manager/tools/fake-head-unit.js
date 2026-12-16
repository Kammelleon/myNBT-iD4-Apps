// SPDX-License-Identifier: GPL-3.0-only
const fs = require('node:fs/promises');
const { createHash } = require('node:crypto');
const { dirname, join } = require('node:path');
const { InstallError } = require('#nbt/errors');
const { posixCksum } = require('#nbt/cksum');
const { DIRECTORY, FRAMEWORK } = require('#boost/paths');
const { elf, readerBytes } = require('./fake-payload');

const empty = Buffer.alloc(0);

class FakeHeadUnit {
  constructor(root) {
    this.root = root;
    this.sent = [];
    this.entries = [];
  }

  path(remote) {
    return join(this.root, remote.slice(1));
  }

  async seed() {
    // a head unit without any package has no Plugins folder
    await fs.mkdir(dirname(dirname(this.path(DIRECTORY))), { recursive: true });
    await fs.mkdir(this.path('/opt/hmi/lib'), { recursive: true });
    await fs.mkdir(this.path('/fs/ram3'), { recursive: true });
    const [app, core] = Object.values(FRAMEWORK);
    await fs.writeFile(this.path(app), elf(['app_export']));
    await fs.writeFile(this.path(core), elf(['core_export']));
  }

  async execute(command, { stdin, check }) {
    this.sent.push(command);
    this.entries.push([command, createHash('sha256').update(stdin).digest('hex')]);
    await this.beforeCommand?.(command);
    let code = 0;
    let stdout = empty;
    let stderr = empty;
    try {
      const paths = [...command.matchAll(/'([^']+)'/g)].map(([, path]) => path);
      const [path, destination] = paths.map(path => this.path(path));
      // the Manager's lock: taken with two folders, released with one check
      if (/^mkdir '[^']+' && mkdir '[^']+'$/.test(command)) {
        await fs.mkdir(path);
        await fs.mkdir(destination);
        return { code, stdout, stderr };
      }
      if (/^test -d '[^']+' && rm -r '[^']+'$/.test(command)) {
        await fs.stat(path);
        await fs.rm(destination, { recursive: true });
        return { code, stdout, stderr };
      }
      const verb = command.split(" '", 1)[0];
      switch (verb) {
        case 'test -L':
          code = (await fs.lstat(path)).isSymbolicLink() ? 0 : 1;
          break;
        case 'test -e':
          await fs.stat(path);
          break;
        case 'test -f':
          code = (await fs.stat(path)).isFile() ? 0 : 1;
          break;
        case 'test -d':
          code = (await fs.stat(path)).isDirectory() ? 0 : 1;
          break;
        case 'mkdir -p':
          await fs.mkdir(path, { recursive: true });
          break;
        case 'mkdir':
          await fs.mkdir(path);
          break;
        case 'ls -a':
          stdout = Buffer.from(['.', '..', ...await fs.readdir(path)].join('\n') + '\n');
          break;
        case 'ls':
          stdout = Buffer.from((await fs.readdir(path)).join('\n') + '\n');
          break;
        case 'rm -rf':
          await fs.rm(path, { force: true, recursive: true });
          break;
        case 'rm -r':
          await fs.stat(path);
          await fs.rm(path, { recursive: true });
          break;
        case 'rm -f':
          await fs.rm(path, { force: true });
          break;
        case 'cat >':
          await fs.writeFile(path, paths[0].endsWith('/' + this.corrupt + '.tmp')
            ? Buffer.concat([stdin, Buffer.from('corrupt')]) : stdin);
          break;
        case 'cat':
          stdout = await fs.readFile(path);
          break;
        case 'cksum': {
          const data = await fs.readFile(path);
          stdout = Buffer.from(posixCksum(data) + ' ' + data.length + ' ' + paths[0] + '\n');
          break;
        }
        case 'chmod 0644':
        case 'chmod 0755':
          await fs.chmod(path, Number.parseInt(verb.split(' ')[1], 8));
          if (destination) await fs.rename(destination, this.path(paths[2]));
          break;
        case 'cp': {
          await fs.copyFile(path, destination);
          await fs.chmod(destination, 0o700);
          if (!(await fs.readFile(destination)).equals(readerBytes)) throw new Error('Unexpected fake reader');
          const args = command.split("' ").at(-1).replace(/ 2>&1$/, '');
          stdout = Buffer.from('reader ' + args + '\n');
          code = 5;
          break;
        }
        default:
          throw new Error('Unhandled fake command: ' + command);
      }
    } catch (error) {
      if (!error.code) throw error;
      code = 1;
      stderr = Buffer.from(error.message);
    }
    if (check && code !== 0) throw new InstallError('Command failed (' + code + '): ' + command + '\n' + stderr);
    return { code, stdout, stderr };
  }

  close() {}
}

module.exports = { FakeHeadUnit };
