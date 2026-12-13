// SPDX-License-Identifier: GPL-3.0-only
// install the actual staged QNX programs into a disposable local filesystem
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join, resolve, basename } = require('node:path');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { discoverApps } = require('#main/apps');
const { DIRECTORY, FRAMEWORK, PAYLOAD } = require('./installer/paths');

async function check(directory) {
  const root = resolve(__dirname, '../..');
  const app = discoverApps(root).get('boost-sport');
  const payload = join(root, 'build/payload/boost-sport');
  const { files, providers } = await app.loadPayload(payload, true);
  const unit = new FakeHeadUnit(directory);
  await unit.seed();
  for (const path of Object.values(FRAMEWORK)) {
    await fs.copyFile(join(root, 'local/hmi-libs', basename(path)), unit.path(path));
  }
  const remote = app.remote(unit);
  const log = () => {};
  await app.install(remote, providers, files, log);
  const status = await app.status(remote, log);
  assert(status.installed && status.flags.armed && !status.proven);
  assert.equal(app.fileCount, 7);
  for (const file of PAYLOAD) {
    assert.deepEqual(await fs.readFile(join(unit.path(DIRECTORY), file)), files[file]);
  }
  await app.uninstall(remote, log);
  assert(!(await app.status(remote, log)).installed);
  await assert.rejects(fs.stat(unit.path(DIRECTORY)), { code: 'ENOENT' });
  console.log('Performance package OK, seven files verified, then removed locally');
}

async function run() {
  const temp = await fs.mkdtemp(resolve(__dirname, '../../build/boost-sport/install-test-'));
  try {
    await check(temp);
  } finally {
    await fs.rm(temp, { recursive: true, force: true });
  }
}

run().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
