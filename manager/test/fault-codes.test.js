// SPDX-License-Identifier: GPL-3.0-only
// Apps Manager discovery, staging and install tests for Fault memory
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join, resolve } = require('node:path');
const { fileURLToPath } = require('node:url');
const { spawnSync } = require('node:child_process');
const { test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { elf } = require('#tools/fake-payload');
const paths = require('../../apps/fault-codes/installer/paths');

const repository = resolve(__dirname, '../..');
const app = discoverApps(repository).get('fault-codes');
const { DIRECTORY, FILES, LIBRARY, LOG, PAYLOAD, READER, TEXTS } = paths;
const LOGGER = 'nbt_log';
const quiet = () => {};

async function fixture(t) {
  const root = await fs.mkdtemp(join(tmpdir(), 'fault-codes-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const page = join(root, 'page');
  await fs.mkdir(page);
  for (const name of FILES) await fs.writeFile(join(page, name), name);
  await fs.writeFile(join(page, LIBRARY), elf(['pluginAppInfo'], ['app_export', 'core_export']));
  await fs.writeFile(join(page, 'symbols.txt'), 'libAppFramework.A.so app_export\nlibCoreFramework.A.so core_export\n');
  return { root, page };
}

function stage(root, page, ...args) {
  return spawnSync(process.execPath, [join(repository, 'manager/tools/stage_payload.js'), 'fault-codes', page, ...args],
    { cwd: root, encoding: 'utf8' });
}

test('Fault memory is discoverable with its icon and eight payload files', async () => {
  assert.equal(app.name, 'Fault memory');
  assert.equal(app.description, 'Read and clear the fault memory of the engine and the head unit.');
  assert.equal(app.license, 'GPL-3.0-only AND PolyForm-Noncommercial-1.0.0');
  assert.equal(app.fileCount, 8);
  await fs.access(fileURLToPath(app.image));
});

test('staging requires the reader, the logger and the descriptions, then stages all eight files', async t => {
  const { root, page } = await fixture(t);
  const reader = join(root, READER);
  const logger = join(root, LOGGER);
  const texts = join(root, TEXTS);
  const missing = stage(root, page, reader, logger, texts);
  assert.equal(missing.status, 1);
  assert.match(missing.stderr, /nbt_faults missing:.*nbt_faults/);
  await fs.writeFile(reader, elf());
  await fs.writeFile(logger, elf());
  const noTexts = stage(root, page, reader, logger, texts);
  assert.equal(noTexts.status, 1);
  assert.match(noTexts.stderr, /dtc-texts.txt missing/);
  await fs.writeFile(texts, 'C 63 A1B201|Description\n');
  const staged = stage(root, page, reader, logger, texts);
  assert.equal(staged.status, 0, staged.stderr);
  const payload = join(root, 'build', 'payload', 'fault-codes');
  assert.deepEqual((await fs.readdir(payload)).sort(), [...PAYLOAD, 'symbols.txt'].sort());
  const { files } = await app.loadPayload(payload, true);
  assert.deepEqual(files[READER], elf());
  assert.equal(files[TEXTS].toString(), 'C 63 A1B201|Description\n');
});

test('install and update guard all files and uninstall stays in app scope', async t => {
  const { root, page } = await fixture(t);
  await fs.writeFile(join(page, READER), elf());
  await fs.writeFile(join(page, LOGGER), elf());
  await assert.rejects(app.loadPayload(page, true), /dtc-texts.txt/);
  await fs.writeFile(join(page, TEXTS), 'C 12 A1B201|Description\n');
  const unit = new FakeHeadUnit(join(root, 'unit'));
  await unit.seed();
  const remote = app.remote(unit);
  const { files, providers } = await app.loadPayload(page, true);
  const install = () => app.install(remote, providers, files, quiet);
  const directory = unit.path(DIRECTORY);
  unit.corrupt = TEXTS;
  await assert.rejects(install(), /Read-back mismatch/);
  await assert.rejects(fs.stat(join(directory, 'armed')), { code: 'ENOENT' });
  unit.corrupt = undefined;
  await install();
  assert.deepEqual((await fs.readdir(directory)).sort(), [...PAYLOAD, 'armed'].sort());
  for (const name of PAYLOAD) assert.deepEqual(await fs.readFile(join(directory, name)), files[name]);
  assert.ok(unit.sent.some(command => command.startsWith('chmod 0755 ') && command.includes(READER)));
  assert.ok(unit.sent.some(command => command.startsWith('chmod 0644 ') && command.includes(TEXTS)));
  await fs.writeFile(join(directory, 'disabled'), '1\n');
  await install();
  assert.equal((await app.status(remote, quiet)).proven, false);
  await fs.writeFile(join(directory, 'proven'), '1\n');
  assert.equal((await app.status(remote, quiet)).proven, true);
  await install();
  await assert.rejects(fs.stat(join(directory, 'proven')), { code: 'ENOENT' });
  await fs.writeFile(unit.path(LOG), 'load: attempt recorded\nproof: attempt removed\n');
  await app.saveLogs(remote, root, quiet);
  assert.match(await fs.readFile(join(root, 'fault-codes-page.log'), 'utf8'), /proof: attempt removed/);
  await assert.rejects(remote.run("rm -f '/fs/ram3/boost-and-torque-reader.lock'"), /outside/);
  await app.uninstall(remote, quiet);
  await assert.rejects(fs.stat(directory), { code: 'ENOENT' });
});
