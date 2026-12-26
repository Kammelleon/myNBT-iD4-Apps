// SPDX-License-Identifier: GPL-3.0-only
// the channels file of the Injectors page for each engine it knows
const test = require('node:test');
const assert = require('node:assert/strict');
const channels = require('../channels');
const { profilesFor } = require('#nbt/profiles');

const ENGINES = ['D70BX7A0', 'D72N47A0', 'D73N57A0', 'D73N57E0', 'D75BX7A0'];
const unit = table => ({ ecu: '12', unit: 'engine', status: 'known', table, name: table });

test('the DDE7 diesels are offered and no other engine', () => {
  const offered = channels.settingsFields[0].options.map(option => option.value).filter(Boolean);
  assert.deepEqual(offered.sort(), ENGINES);
  for (const table of ['D83BX7C0', 'MEVD172Y']) {
    assert.match(channels.fromProfile(profilesFor([unit(table)])).note, /no values/);
  }
});

test('every engine gets its corrections, battery, cylinders and the byte with the charge', () => {
  for (const table of ENGINES) {
    const { settings } = channels.fromProfile(profilesFor([unit(table)]));
    assert.deepEqual(settings, { '12': table });
    const files = channels.prepareFiles({ dids: settings });
    const lines = files.channels.toString().split('\n');
    assert.deepEqual(lines.slice(0, 6), [1, 2, 3, 4, 5, 6].map(i => `12 559${i} 2 0.003052 1 -100 0 list`));
    assert.deepEqual(lines.slice(6), ['12 428D 2 0.00025 1 6 0 list', '12 5956 1 1 1 0 0 list', '12 4023 1 1 1 0 0 at=17', '']);
    assert.equal(files.tables.toString(), JSON.stringify(settings) + '\n');
    assert.deepEqual(channels.match(files.channels.toString(), files.tables.toString()), settings);
  }
});

test('nothing chosen writes nothing', () => {
  assert.deepEqual(channels.prepareFiles({ dids: { '12': '' } }), { channels: null, tables: null });
});
