// SPDX-License-Identifier: GPL-3.0-only
// install the actual staged QNX programs of a Sport page app into a disposable local filesystem
// usage: node tools/test/sport_package.js <app-id>|both
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join, resolve } = require('node:path');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { discoverApps } = require('#main/apps');
const { chosenPayload, payloads, styleFolder } = require('#nbt/style-choice');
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

async function installed(app, { style, dids }, unit) {
  const folder = styleFolder(app, join(root, 'build/payload', app.id), style, dids);
  const { files, providers, style: found } = await app.loadPayload(folder, true);
  if (app.styles) assert.equal(found, chosenPayload(app, style, dids), folder);
  const remote = app.remote(unit);
  await app.install(remote, providers, files, log, undefined, { style, dids });
  return { app, style, files, remote, paths: require(join(root, 'apps', app.id, 'installer/paths')) };
}

async function verify(unit, { app, style, files, remote, paths: { DIRECTORY, PAYLOAD } }) {
  const status = await app.status(remote, log);
  assert(status.installed && status.flags.armed && !status.proven);
  if (app.styles) assert.equal(status.style, style);
  assert.equal(app.fileCount, PAYLOAD.length);
  for (const file of PAYLOAD) {
    assert.deepEqual(await fs.readFile(join(unit.path(DIRECTORY), file)), files[file]);
  }
}

async function check(apps, index, directory) {
  const unit = await headUnit(directory);
  const remaining = [];
  for (const app of apps) {
    const all = payloads(app);
    remaining.push(await installed(app, all[index] ?? all[0], unit));
  }
  assert.equal(new Set(remaining.map(item => item.paths.DIRECTORY)).size, apps.length);
  for (const item of remaining) await verify(unit, item);
  while (remaining.length) {
    const { app, style, remote, paths: { DIRECTORY, PAYLOAD } } = remaining.shift();
    await app.uninstall(remote, log);
    assert(!(await app.status(remote, log)).installed);
    await assert.rejects(fs.stat(unit.path(DIRECTORY)), { code: 'ENOENT' });
    for (const item of remaining) await verify(unit, item);
    console.log(app.name, style ?? '', 'removed after verifying', PAYLOAD.length, 'files,', remaining.length, 'intact');
  }
}

async function run(id) {
  const ids = ['boost-sport', 'acceleration-timer', 'trip-and-fuel', 'g-force', 'engine-temperatures',
    'tuning-health', 'particulate-filter', 'xdrive', 'my-dash', 'mhd', 'battery',
    'cylinder-balance', 'oil-pressure', 'trip-cost', 'modo-sovietico'];
  if (id !== 'both' && id !== 'boost-and-torque' && !ids.includes(id)) {
    throw new Error('usage: sport_package.js <app-id>|both');
  }
  const available = discoverApps(root);
  const apps = (id === 'both' ? ids : [id]).map(name => available.get(name));
  const rounds = Math.max(...apps.map(app => payloads(app).length));
  const folder = join(root, 'build', id === 'both' ? ids[0] : id);
  await fs.mkdir(folder, { recursive: true });
  const temp = await fs.mkdtemp(join(folder, 'install-test-'));
  try {
    for (let i = 0; i < rounds; ++i) await check(apps, i, join(temp, String(i)));
  } finally {
    await fs.rm(temp, { recursive: true, force: true });
  }
}

run(process.argv[2]).catch(error => {
  console.error(error);
  process.exitCode = 1;
});
