// SPDX-License-Identifier: GPL-3.0-only
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { spawnSync } = require('node:child_process');
const { tmpdir } = require('node:os');
const { join, resolve } = require('node:path');
const { fileURLToPath } = require('node:url');
const { test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { elf } = require('#tools/fake-payload');
const { DIRECTORY, PAYLOAD, LIBRARY, LOG, MANIFEST, OBSOLETE } = require('../../apps/engine-temperatures/installer/paths');

const apps = discoverApps(resolve(__dirname, '../..'));
const app = apps.get('engine-temperatures');

test('Apps Manager discovers both pages and the temperature preview', async () => {
  assert.ok(apps.has('boost-and-torque'));
  assert.equal(app.name, 'Engine temperatures');
  assert.equal(app.license, 'GPL-3.0-only');
  assert.equal(app.fileCount, 5);
  await fs.access(fileURLToPath(app.image));
});

async function setup(t) {
  const root = await fs.mkdtemp(join(tmpdir(), 'temperatures-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  const remote = app.remote(unit);
  for (const name of PAYLOAD) await fs.writeFile(join(root, name), name);
  await fs.writeFile(join(root, LIBRARY), elf(['pluginAppInfo'], ['app_export', 'core_export']));
  await fs.writeFile(join(root, 'symbols.txt'), 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n');
  const { files, providers } = await app.loadPayload(root, true);
  const install = () => app.install(remote, providers, files, () => {});
  return { root, unit, remote, install, files };
}

test('temperature install, update, startup guard, logs and removal stay in scope', async t => {
  const { root, unit, remote, install, files } = await setup(t);
  const quiet = () => {};
  assert.equal((await app.status(remote, quiet)).installed, false);
  await install();
  const directory = unit.path(DIRECTORY);
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed'].sort());
  for (const name of PAYLOAD) assert.deepEqual(await fs.readFile(join(directory, name)), files[name]);
  for (const name of ['attempt', 'disabled', ...OBSOLETE]) await fs.writeFile(join(directory, name), '1\n');
  assert.ok((await app.status(remote, quiet)).flags.disabled);
  await install();
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed'].sort());
  assert.ok(unit.sent.some(command => command.startsWith("chmod 0755 '") && command.includes('temperature_panel')));
  const data = 'load: attempt recorded\nproof: attempt removed\n';
  await fs.writeFile(unit.path(LOG), data);
  const status = await app.status(remote, quiet);
  assert.deepEqual(status.flags, { armed: true, disabled: false, attempt: false });
  assert.ok(status.proven);
  await app.saveLogs(remote, root, quiet);
  assert.equal(await fs.readFile(join(root, 'engine-temperatures-page.log'), 'utf8'), data);
  await assert.rejects(remote.run("rm -f '/fs/ram3/nbt_boost'"), /outside/);
  await assert.rejects(remote.run("cat '/fs/ram3/boost-and-torque-page.log'"), /outside/);
  await app.uninstall(remote, quiet);
  await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
  assert.ok(unit.sent.every(command => !/boost|speed|reader/i.test(command)));
});

test('staging requires the temperature painter and removes the old image archive', async t => {
  const { root } = await setup(t);
  const target = join(root, 'build', 'payload', 'engine-temperatures');
  await fs.mkdir(target, { recursive: true });
  for (const name of OBSOLETE) await fs.writeFile(join(target, name), 'old image archive');
  const stager = resolve(__dirname, '../tools/stage_payload.js');
  const stage = () => spawnSync(process.execPath, [stager, 'engine-temperatures', root], {
    cwd: root, encoding: 'utf8',
  });
  assert.equal(stage().status, 0);
  assert.deepEqual((await fs.readdir(target)).sort(), [...PAYLOAD, 'symbols.txt'].sort());
  await fs.unlink(join(root, 'temperature_panel'));
  const failed = stage();
  assert.equal(failed.status, 1);
  assert.match(failed.stderr, /temperature_panel/);
});

test('bad temperature payload and failed read-back leave the guard unarmed', async t => {
  const { root, unit, install } = await setup(t);
  await fs.writeFile(join(root, 'symbols.txt'), '');
  await assert.rejects(app.loadPayload(root, true), /does not match/);
  unit.corrupt = MANIFEST;
  await assert.rejects(install(), /Read-back mismatch/);
  await assert.rejects(fs.stat(unit.path(DIRECTORY + '/armed')), { code: 'ENOENT' });
});

test('every apps/<id>/app.json names a preview and a license, and an app without an installer is not offered', async () => {
  const root = resolve(__dirname, '../..');
  for (const id of ['boost-and-torque', 'engine-temperatures', 'android-auto-and-carplay']) {
    const entry = JSON.parse(await fs.readFile(join(root, 'apps', id, 'app.json'), 'utf8'));
    for (const field of ['name', 'description', 'image', 'license']) assert.equal(typeof entry[field], 'string', id + ' ' + field);
    await fs.access(join(root, 'apps', id, 'LICENSE.md'));
    assert.equal(apps.has(id), Boolean(entry.installer), id);
  }
});
