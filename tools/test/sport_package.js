// SPDX-License-Identifier: GPL-3.0-only
// install the actual staged QNX programs of a Sport page app into a disposable local filesystem
// usage: node tools/test/sport_package.js <app-id>   (boost-sport, acceleration-timer, or both side by side)
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join, resolve } = require('node:path');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { discoverApps } = require('#main/apps');
const { HMI_LIBS } = require('#nbt/page-paths');

const root = resolve(__dirname, '../..');

const log = () => {};

async function headUnit(directory) {
  const unit = new FakeHeadUnit(directory);
  await unit.seed();
  for (const name of HMI_LIBS) {
    await fs.copyFile(join(root, 'local/hmi-libs', name), unit.path('/opt/hmi/lib/' + name));
  }
  return unit;
}

async function installed(id, unit) {
  const app = discoverApps(root).get(id);
  const { files, providers } = await app.loadPayload(join(root, 'build/payload', id), true);
  const remote = app.remote(unit);
  await app.install(remote, providers, files, log);
  return { app, files, remote, paths: require(join(root, 'apps', id, 'installer/paths')) };
}

async function check(id, directory) {
  const unit = await headUnit(directory);
  const { app, files, remote, paths: { DIRECTORY, PAYLOAD } } = await installed(id, unit);
  const status = await app.status(remote, log);
  assert(status.installed && status.flags.armed && !status.proven);
  assert.equal(app.fileCount, PAYLOAD.length);
  for (const file of PAYLOAD) {
    assert.deepEqual(await fs.readFile(join(unit.path(DIRECTORY), file)), files[file]);
  }
  await app.uninstall(remote, log);
  assert(!(await app.status(remote, log)).installed);
  await assert.rejects(fs.stat(unit.path(DIRECTORY)), { code: 'ENOENT' });
  console.log(app.name + ' package OK, ' + PAYLOAD.length + ' files verified, then removed locally');
}

// both apps in one head unit: removing one leaves the other's files, reader copy and markers alone
async function both(directory) {
  const unit = await headUnit(directory);
  const performance = await installed('boost-sport', unit);
  const timer = await installed('acceleration-timer', unit);
  assert.notEqual(performance.paths.DIRECTORY, timer.paths.DIRECTORY);
  await performance.app.uninstall(performance.remote, log);
  assert(!(await performance.app.status(performance.remote, log)).installed);
  assert((await timer.app.status(timer.remote, log)).installed);
  for (const file of timer.paths.PAYLOAD) {
    assert.deepEqual(await fs.readFile(join(unit.path(timer.paths.DIRECTORY), file)), timer.files[file]);
  }
  await timer.app.uninstall(timer.remote, log);
  console.log('Performance and Acceleration Timer installed side by side, each removed without the other');
}

async function run(id) {
  const ids = ['boost-sport', 'acceleration-timer', 'trip-and-fuel', 'g-force'];
  if (id !== 'both' && !ids.includes(id)) throw new Error('usage: sport_package.js <app-id>|both');
  const folder = join(root, 'build', id === 'both' ? ids[0] : id);
  await fs.mkdir(folder, { recursive: true });
  const temp = await fs.mkdtemp(join(folder, 'install-test-'));
  try {
    await (id === 'both' ? both(temp) : check(id, temp));
  } finally {
    await fs.rm(temp, { recursive: true, force: true });
  }
}

run(process.argv[2]).catch(error => {
  console.error(error);
  process.exitCode = 1;
});
