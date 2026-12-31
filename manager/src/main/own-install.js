// SPDX-License-Identifier: GPL-3.0-only
// which release file replaces this copy of the Manager, and how that file becomes a program that can start
const { execFile } = require('node:child_process');
const fs = require('node:fs/promises');
const { join, posix } = require('node:path');
const { promisify } = require('node:util');
const { InstallError } = require('#nbt/errors');

const run = (program, args) => promisify(execFile)(program, args);

// what is copied over the old Manager and what is started; an exe and an AppImage are one file
const plain = async file => ({ source: file, program: file });

const portable = path => ({ path, ext: '.exe', asset: /^myNBT-Apps-Manager(-[\d.]+)?\.exe$/, prepare: plain });

const appImage = path => ({ path, ext: '.AppImage', asset: /^myNBT-Apps-Manager-[\d.]+-linux-x86_64\.AppImage$/,
  prepare: async file => {
    await fs.chmod(file, 0o755);
    return plain(file);
  } });

// a Mac app is a folder inside the downloaded disk image
function bundle(path, inside, arch, tool) {
  return { path, ext: '.dmg', asset: new RegExp(`^myNBT-Apps-Manager-[\\d.]+-macos-${arch}\\.dmg$`),
    // synced before the old app is removed, or a power loss could leave neither
    copy: async (from, to) => {
      await tool('ditto', [from, to]);
      await tool('sync', []);
    },
    prepare: async (dmg, folder, version) => {
      const [mount, source] = [join(folder, 'mounted'), join(folder, version + '.app')];
      await tool('hdiutil', ['attach', '-nobrowse', '-readonly', '-mountpoint', mount, dmg]);
      try {
        const name = (await fs.readdir(mount)).find(entry => entry.endsWith('.app'));
        if (!name) throw new InstallError('The disk image holds no app.');
        await fs.rm(source, { recursive: true, force: true });
        await tool('ditto', [join(mount, name), source]);
      } finally {
        await tool('hdiutil', ['detach', mount, '-force']).catch(() => {});
      }
      return { source, program: join(source, inside) };
    } };
}

// null: a copy that has no updates. manual: it only says that a newer version is out
function ownInstall({ platform, arch, env, execPath, tool = run }) {
  if (platform === 'win32') return env.PORTABLE_EXECUTABLE_FILE ? portable(env.PORTABLE_EXECUTABLE_FILE) : null;
  if (platform === 'linux') {
    return env.APPIMAGE ? appImage(env.APPIMAGE)
      : { manual: true, asset: /^myNBT-Apps-Manager-[\d.]+-linux-x64\.tar\.gz$/ };
  }
  const mac = platform === 'darwin' && /^(.+\.app)\/(Contents\/MacOS\/[^/]+)$/.exec(execPath);
  return mac ? bundle(mac[1], posix.normalize(mac[2]), arch, tool) : null;
}

module.exports = { ownInstall, portable };
