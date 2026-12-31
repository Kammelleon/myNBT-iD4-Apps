// SPDX-License-Identifier: GPL-3.0-only
// the apps in another language on real QNX: install, read back, change, repair, remove
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { after, before, test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { framework } = require('../tools/qnx/framework');
const { openManager, ROOT } = require('../tools/qnx/window');

// NBT_TEST_APPS=battery,mhd: only these, so that several runs can share the work
const only = process.env.NBT_TEST_APPS?.split(',');
const pages = [...discoverApps(ROOT)].filter(([id, app]) => !app.releases && (!only || only.includes(id)));
const LANGUAGES = JSON.parse(require('node:fs').readFileSync(join(ROOT, 'build/payload/languages.json'), 'utf8')).map(({ id }) => id);
let manager;

before(async () => {
  manager = await openManager(['languages', ...only ?? []].join('-'));
  await framework(manager, ROOT, pages.map(([id]) => id));
  await manager.connect();
});
after(() => manager?.stop());

const present = path => manager.shell(`test -e '${path}' && echo yes || echo no`).then(text => text.trim() === 'yes');

for (const [index, [id, app]] of pages.entries()) {
  const { paths } = app.remote({});
  const file = paths.managedPath('language');
  const pack = language => fs.readFile(join(ROOT, 'build/payload', id, 'languages', language, 'language'), 'utf8');

  // as the window does it: the status of a new connection, then the check for the language it shows
  async function shows(language) {
    const state = (await manager.connect())[id];
    assert.ok(state.installed && state.flags.armed && !state.error, JSON.stringify(state));
    assert.equal(state.language, language);
    assert.deepEqual(await manager.operate(id, 'check-update', { language }), { current: true });
    assert.equal(await present(file + '.tmp'), false);
  }

  test(app.name + ': installed in a language, changed to another one and back to English', async () => {
    // every app in three languages, and all of them once in the first app
    for (const language of index ? ['uk', 'zh', 'ko'] : LANGUAGES) {
      await manager.operate(id, 'install', { language });
      assert.equal(await manager.shell(`cat '${file}'`), await pack(language));
      await shows(language);
    }
    assert.deepEqual(await manager.operate(id, 'check-update', { language: 'en' }), { current: false });
    await manager.operate(id, 'install', { language: 'en' });
    assert.equal(await present(file), false);
    await shows('en');
  });

  test(app.name + ': an unknown language changes nothing, and a damaged file is repaired', async () => {
    await manager.operate(id, 'install', { language: 'de' });
    await assert.rejects(manager.operate(id, 'install', { language: 'xx' }), /does not have the language xx/);
    await assert.rejects(manager.operate(id, 'install', { language: '../de' }), /Unknown language/);
    await shows('de');
    const large = 'de\n' + 'a'.repeat(200000);
    for (const [text, language] of [['', 'en'], ['damaged', 'en'], [large, 'en'], ['de\nBoost\n', 'de']]) {
      await manager.shell(`cat > '${file}'`, text);
      assert.equal((await manager.connect())[id].language, language, text.slice(0, 20));
      assert.deepEqual(await manager.operate(id, 'check-update', { language }), { current: false });
    }
    await manager.operate(id, 'install', { language: 'de' });
    await shows('de');
  });

  test(app.name + ': an install cut short while the language is written is repaired', async () => {
    manager.hooks.before = command => { if (command === `cat > '${file}.tmp'`) manager.drop(); };
    await assert.rejects(manager.operate(id, 'install', { language: 'ja' }));
    delete manager.hooks.before;
    await manager.restart();
    const state = (await manager.connect())[id];
    assert.ok(!state.error && !state.flags.armed, JSON.stringify(state));
    await manager.operate(id, 'install', { language: 'ja' });
    await shows('ja');
  });

  test(app.name + ': uninstalled with its language', async () => {
    if (app.beforeRemoval) await assert.rejects(manager.operate(id, 'uninstall'), /the car gave no clear answer/);
    assert.equal((await manager.operate(id, 'uninstall')).restartRequired, true);
    await manager.restart();
    assert.equal((await manager.connect())[id].installed, false);
    assert.equal(await present(paths.DIRECTORY), false);
  });
}
