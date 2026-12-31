// SPDX-License-Identifier: GPL-3.0-only
// update a really packaged Manager on macOS or Linux: the built file is offered as version 99, started and put in place
// usage: node manager/tools/update_smoke.js <built .dmg or .AppImage> [arguments for the Manager]
const { execFileSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { existsSync } = require('node:fs');
const os = require('node:os');
const { join, resolve } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { ManagerUpdater } = require('#main/updater');
const { ownInstall } = require('#main/own-install');

const mac = process.platform === 'darwin';
const NAME = 'myNBT Apps Manager';

async function main(built) {
  const root = await fs.mkdtemp(join(os.tmpdir(), 'mynbt-update-'));
  const installed = join(root, mac ? NAME + '.app' : 'Manager.AppImage');
  if (mac) {
    const mount = join(root, 'mount');
    execFileSync('hdiutil', ['attach', '-nobrowse', '-readonly', '-mountpoint', mount, built]);
    execFileSync('ditto', [join(mount, NAME + '.app'), installed]);
    execFileSync('hdiutil', ['detach', mount, '-force']);
  } else await fs.writeFile(installed, 'an old version', { mode: 0o755 });

  const bytes = await fs.readFile(built);
  const name = `myNBT-Apps-Manager-99.0.0-${mac ? 'macos-' + process.arch + '.dmg' : 'linux-x86_64.AppImage'}`;
  const release = { tag_name: 'v99.0.0', assets: [{ name, size: bytes.length,
    digest: 'sha256:' + createHash('sha256').update(bytes).digest('hex'),
    browser_download_url: 'https://github.com/Kammelleon/myNBT-iD4-Apps/releases/download/v99.0.0/' + name }] };
  const kind = ownInstall({ platform: process.platform, arch: process.arch, env: { APPIMAGE: installed },
    execPath: join(installed, 'Contents/MacOS', NAME) });
  // the new version answers in its own settings folder, so the old one has to watch the same
  const userData = mac ? join(os.homedir(), 'Library/Application Support', NAME) : join(os.homedir(), '.config', NAME);
  const folder = join(userData, 'update');
  const updater = new ManagerUpdater({ version: '0.0.0', kind, exe: installed, folder,
    fetch: async url => url.startsWith('https://api.') ? Response.json(release) : new Response(bytes) });
  await updater.check();
  await updater.download(() => {});
  try {
    await updater.restart();
    for (let tries = 0; existsSync(installed + '.mynbt-update'); tries += 1) {
      if (tries > 300) throw new Error('the new version never took its place');
      await delay(200);
    }
    if (!mac && !bytes.equals(await fs.readFile(installed))) throw new Error('the old file is still there');
    console.log('The new version started and took the old one\'s place.');
  } finally {
    try {
      execFileSync('pkill', ['-9', '-f', mac ? join(folder, '99.0.0.app') : 'mynbt|99\\.0\\.0\\.AppImage']);
    } catch { /* nothing left to stop */ }
  }
}

main(resolve(process.argv[2])).then(() => process.exit(0), error => {
  console.error(error.message);
  process.exit(1);
});
