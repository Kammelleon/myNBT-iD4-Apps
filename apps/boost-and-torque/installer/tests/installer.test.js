// SPDX-License-Identifier: GPL-3.0-only
// engine table selection, installation and readback for Boost and Torque
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { choices, profilesFor, PROFILES, suggestions } = require('#nbt/profiles');
const { FIELD } = require('#nbt/units-setting');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const app = require('../descriptor');
const { fromProfile, matchTable, parseProfile, profileLine } = require('../dids');
const { managedPath } = require('../paths');
const { boostPayload } = require('./payload');

const quiet = () => {};
const petrol = '12 4205 0.078125 4201 0.0390625\n';
const diesel = '12 4841 0.091554 4CF0 0.030518 list\n';

async function setup(t) {
  const root = await fs.mkdtemp(join(__dirname, 'head-unit-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const fake = new FakeHeadUnit(join(root, 'car'));
  await fake.seed();
  await boostPayload(join(root, 'payload'));
  const { providers, files } = await app.loadPayload(join(root, 'payload'), true);
  const nbt = app.remote(fake);
  const file = name => fake.path(managedPath(name));
  const install = dids => app.install(nbt, providers, files, quiet, undefined, { dids });
  const status = () => app.status(nbt, quiet);
  return { fake, file, install, status };
}

test('only the engine table and Units are shown, with every usable pressure pair', () => {
  const [field, units] = app.settingsFields;
  assert.deepEqual(app.settingsFields.map(f => f.key), ['12', 'units']);
  assert.deepEqual(units, FIELD);
  assert.equal(choices(app), undefined);
  assert.equal(field.label, 'Engine control unit table');
  assert.equal(field.value, '');
  assert.deepEqual(field.options[0], { value: '', label: 'Not selected' });
  assert.ok(field.options.some(o => o.value === 'MEVD172' && o.label === 'MEVD17.2 (MEVD172)'));
  const remote = app.remote({});
  const expected = [];
  for (const [table, { ecu, values }] of Object.entries(PROFILES)) {
    const profile = fromProfile({ [ecu]: { table, values } });
    if (!profile) continue;
    expected.push(table);
    const prepared = remote.prepareSettings({ dids: { 12: table } });
    assert.equal(prepared.dids.toString(), profileLine(profile.settings));
  }
  assert.deepEqual(field.options.slice(1).map(o => o.value), expected);
  assert.equal(remote.prepareSettings({}).dids, null);
  assert.equal(remote.prepareSettings({ dids: parseProfile(petrol) }).dids, null);
  assert.throws(() => remote.prepareSettings({ dids: { 12: 'toString' } }), /Unknown engine/);
});

test('detection suggests just the engine table and keeps the detected name for the note', () => {
  const apps = new Map([['boost', app]]);
  const unit = { status: 'known', ecu: '12', table: 'MEVD172', name: 'MEVD17.2' };
  assert.deepEqual(suggestions(apps, profilesFor([unit])).boost,
    { name: unit.name, table: unit.table, settings: { 12: unit.table } });
  assert.deepEqual(app.fromProfile(profilesFor([{ ...unit, table: 'unknown' }])).settings, { 12: '' });
  assert.equal(app.fromProfile({}), null);
});

test('invalid pressure pairs are excluded before the table can be selected', () => {
  const { boost_abs, ambient } = PROFILES.MEVD172.values;
  for (const change of [{ bytes: 1 }, { signed: true }, { add: 1 }, { unit: 'bar' }, { div: 0 },
    { did: boost_abs.did }, { did: '0' }]) {
    assert.equal(fromProfile({ 12: { values: { boost_abs, ambient: { ...ambient, ...change } } } }), null);
  }
  assert.equal(fromProfile({ 12: { values: { boost_abs } } }), null);
});

test('a detected table and manual replacements write the reader line and restore the exact selection', async t => {
  const { file, install, status } = await setup(t);
  const detected = app.fromProfile({ 12: { table: 'MEVD172', name: 'MEVD17.2' } });
  await install({ ...detected.settings, units: 'imperial' });
  assert.equal(await fs.readFile(file('dids'), 'latin1'), petrol);
  const replacements = [['MEVD172Y', petrol], ['D73N57E0', diesel], ['MSD87', '12 4A2C 0.0390625 4201 0.0829175\n']];
  for (const [table, line] of replacements) {
    await install({ 12: table });
    assert.equal(await fs.readFile(file('dids'), 'latin1'), line);
    assert.deepEqual((await status()).dids, { 12: table, units: 'imperial' });
  }
  await install({ 12: '' });
  for (const name of ['dids', 'dids.sgbd', 'dids.tmp', 'dids.sgbd.tmp']) {
    await assert.rejects(fs.stat(file(name)), { code: 'ENOENT' });
  }
  assert.deepEqual((await status()).dids, { 12: '', units: 'imperial' });
});

test('unverified or interrupted writes cannot identify a table by a shared line alone', async t => {
  const { fake, file, install, status } = await setup(t);
  await install({ 12: 'MEVD172' });
  await fs.writeFile(file('dids'), diesel);
  assert.equal((await status()).dids[12], 'MEVD172');
  // the line 1.3.0 wrote for the Siemens unit
  assert.equal(matchTable(parseProfile('12 4205 0.0829175 4201 0.0829175\n'), 'MSD87', null), 'MSD87');
  assert.equal(matchTable(parseProfile('12 4205 0.0829175 4201 0.0829175\n'), 'MSV90', null), '');
  assert.equal(matchTable(parseProfile(diesel), null, 'D72N47A0'), 'D72N47A0');
  assert.equal(matchTable(parseProfile(diesel), null, 'MSD87'), '');
  await fs.writeFile(file('dids'), petrol);
  fake.corrupt = 'dids.sgbd';
  await assert.rejects(install({ 12: 'MEVD1724' }), /Read-back mismatch/);
  const state = await status();
  assert.equal(state.flags.armed, false);
  assert.equal(state.dids[12], '');
});

test('installing without a table still arms the page and saves Units', async t => {
  const { file, install, status } = await setup(t);
  await install({ 12: '', units: 'metric' });
  const state = await status();
  assert.equal(state.flags.armed, true);
  assert.deepEqual(state.dids, { 12: '', units: 'metric' });
  await assert.rejects(fs.stat(file('dids')), { code: 'ENOENT' });
  await install({ 12: 'MSD87' });
  assert.deepEqual((await status()).dids, { 12: 'MSD87', units: 'metric' });
});
