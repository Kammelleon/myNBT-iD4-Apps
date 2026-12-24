// SPDX-License-Identifier: GPL-3.0-only
// units and cleanup for Sport pages that read their driving data from CDS
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join, resolve } = require('node:path');
const { test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { checkPageUpdate } = require('#nbt/page-update');
const { sportRemote } = require('#nbt/sport-page');
const { FIELD, NOTE } = require('#nbt/units-setting');
const { demoApp } = require('#tools/demo/head-unit');
const { FakeHeadUnit } = require('#tools/fake-head-unit');

const apps = discoverApps(resolve(__dirname, '../..'));
const ids = ['acceleration-timer', 'boost-sport', 'trip-and-fuel'];
const quiet = () => {};
const legacy = ['nbt_sport', 'channels', 'channels.sgbd'].flatMap(name => [name, name + '.tmp']);
const dids = { 12: 'MEVD172', units: 'imperial' };

test('the demo ignores a stale engine choice and saves the selected units', async () => {
  await Promise.all(ids.map(async id => {
    const demo = demoApp(apps.get(id));
    await demo.install(null, null, {}, quiet, quiet, { dids });
    assert.deepEqual((await demo.status(null, quiet)).dids, { units: 'imperial' });
  }));
});

test('an app that shows nothing in metric or imperial units asks for no settings', () => {
  for (const id of ['g-force', 'xdrive']) {
    for (const entry of [apps.get(id), demoApp(apps.get(id))]) {
      for (const key of ['settingsFields', 'settingsTitle', 'settingsNote']) assert.equal(entry[key], undefined, id);
    }
  }
});

for (const id of ids) {
  const app = apps.get(id);
  test(id + ' offers only Units in the Manager and demo', () => {
    for (const entry of [app, demoApp(app)]) {
      assert.equal(entry.settingsTitle, 'Units');
      assert.deepEqual(entry.settingsFields, [FIELD]);
      assert.equal(entry.settingsNote, NOTE);
      assert.equal(entry.fromProfile, undefined);
    }
  });

  test(id + ' removes diagnostic files on update and uninstall and keeps the units on update', async t => {
    const root = await fs.mkdtemp(join(tmpdir(), 'sport-cds-'));
    t.after(() => fs.rm(root, { force: true, recursive: true }));
    const unit = new FakeHeadUnit(root);
    await unit.seed();
    const Remote = sportRemote(require(`../../apps/${id}/installer/paths`), quiet);
    const remote = new Remote(unit);
    const { DIRECTORY, PAYLOAD, WRITABLE } = remote.paths;
    const folder = unit.path(DIRECTORY);
    const files = Object.fromEntries(PAYLOAD.map(name => [name, Buffer.from(name)]));
    const seed = async () => {
      for (const name of legacy) {
        assert.ok(!WRITABLE.includes(name));
        await fs.writeFile(join(folder, name), 'old');
      }
    };
    await app.install(remote, new Map(), files, quiet, quiet, { dids, style: 'basic' });
    assert.deepEqual(await checkPageUpdate(remote, files), { current: true });
    for (const name of legacy) {
      await fs.writeFile(join(folder, name), 'old');
      assert.deepEqual(await checkPageUpdate(remote, files), { current: false }, name);
      await fs.unlink(join(folder, name));
    }
    await seed();
    assert.deepEqual(await checkPageUpdate(remote, files), { current: false });
    assert.deepEqual((await app.status(remote, quiet)).dids, { units: 'imperial' });
    await app.install(remote, new Map(), files, quiet, quiet, { style: 'basic' });
    assert.deepEqual(await checkPageUpdate(remote, files), { current: true });
    assert.deepEqual((await fs.readdir(folder)).sort(), [...PAYLOAD, 'armed', 'units', 'style'].sort());
    assert.deepEqual((await app.status(remote, quiet)).dids, { units: 'imperial' });
    await seed();
    await app.uninstall(remote, quiet);
    await assert.rejects(fs.stat(folder), { code: 'ENOENT' });
  });
}
