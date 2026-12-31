// SPDX-License-Identifier: GPL-3.0-only
// the update on macOS and Linux: which file is offered, and how it takes the old one's place
const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { ManagerUpdater } = require('#main/updater');
const { takePlace } = require('#main/manager-swap');
const { ownInstall } = require('#main/own-install');

const NEW = Buffer.from('new Manager');
const FILES = 'https://github.com/Kammelleon/myNBT-iD4-Apps/releases/download/v1.4.2/';
const asset = name => ({ name, size: NEW.length, browser_download_url: FILES + name,
  digest: 'sha256:' + createHash('sha256').update(NEW).digest('hex') });
const RELEASE = { tag_name: 'v1.4.2', assets: ['1.4.2.exe', '1.4.2-macos-x64.dmg', '1.4.2-macos-arm64.dmg',
  '1.4.2-linux-x64.tar.gz', '1.4.2-linux-x86_64.AppImage'].map(end => asset('myNBT-Apps-Manager-' + end)) };
const fetch = async url => url.startsWith('https://api.') ? Response.json(RELEASE) : new Response(NEW);

async function place(t) {
  const folder = await fs.mkdtemp(join(__dirname, 'install-'));
  t.after(() => fs.rm(folder, { force: true, recursive: true }));
  return folder;
}

test('each system is offered its own file, and only a copy that can replace itself downloads it', async () => {
  const of = (platform, env = {}, arch = 'x64', execPath = '/opt/mynbt') =>
    ownInstall({ platform, env, arch, execPath });
  const mac = '/Applications/My NBT.app/Contents/MacOS/myNBT Apps Manager';
  for (const [kind, name] of [[of('win32', { PORTABLE_EXECUTABLE_FILE: 'M.exe' }), '1.4.2.exe'],
    [of('linux', { APPIMAGE: '/m.AppImage' }), 'linux-x86_64.AppImage'], [of('linux'), 'linux-x64.tar.gz'],
    [of('darwin', {}, 'arm64', mac), 'macos-arm64.dmg'], [of('darwin', {}, 'x64', mac), 'macos-x64.dmg']]) {
    assert.deepEqual(RELEASE.assets.filter(file => kind.asset.test(file.name)).map(file => file.name.endsWith(name)),
      [true], name);
  }
  assert.equal(of('darwin', {}, 'x64', mac).path, '/Applications/My NBT.app');
  assert.equal(of('win32'), null);
  const unpacked = new ManagerUpdater({ version: '1.4.1', kind: of('linux'), folder: 'unused', fetch });
  assert.equal((await unpacked.check()).manual, true);
});

test('a Mac app is unpacked from its disk image and takes the old one\'s place', async t => {
  const root = await place(t);
  const [installed, folder] = [join(root, 'My.app'), join(root, 'update')];
  await fs.mkdir(installed);
  await fs.writeFile(join(installed, 'old'), '');
  const tool = async (program, args) => {
    if (program === 'ditto') await fs.cp(args[0], args[1], { recursive: true });
    else if (args[0] === 'attach') await fs.mkdir(join(args[4], 'myNBT Apps Manager.app', 'new'), { recursive: true });
    else if (args[0] === 'detach') await fs.rm(args[1], { recursive: true, force: true });
  };
  const kind = { ...ownInstall({ platform: 'darwin', arch: 'arm64', env: {}, tool,
    execPath: '/x.app/Contents/MacOS/m' }), path: installed };
  let started;
  const updater = new ManagerUpdater({ version: '1.4.1', kind, exe: installed, folder, fetch, limit: 2000,
    start(program, exe) {
      started = program;
      return { ended: takePlace({ exe, folder, takeLock: async () => {} }).then(() => new Promise(() => {})) };
    } });
  await updater.check();
  await updater.download(() => {});
  await updater.restart();
  assert.equal(started, join(folder, '1.4.2.app', 'Contents/MacOS/m'));
  await new Promise(resolve => setTimeout(resolve, 500));
  assert.deepEqual(await fs.readdir(installed), ['new']);
  assert.deepEqual((await fs.readdir(root)).sort(), ['My.app', 'update']);
  // the running new version keeps its unpacked app; the next ordinary start removes it
  await new ManagerUpdater({ version: '1.4.2', kind, exe: installed, folder, fetch, replaces: true,
    takeLock: async () => {} }).finish().catch(() => {});
  assert.ok((await fs.readdir(folder)).includes('1.4.2.app'));
  await new ManagerUpdater({ version: '1.4.2', kind, exe: installed, folder, fetch }).finish();
  assert.ok(!(await fs.readdir(folder)).includes('1.4.2.app'));
});
