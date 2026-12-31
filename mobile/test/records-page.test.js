// SPDX-License-Identifier: GPL-3.0-only
// the offer to save the record after Open SSH, and what the page says about a file
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const vm = require('node:vm');

function page({ choice = false, unlock = async () => ({}), answer = () => ({ value: { vinEnd: '67890AB' } }) } = {}) {
  const context = vm.createContext({});
  vm.runInContext(readFileSync(join(__dirname, '../www/records.js'), 'utf8'), context);
  const sent = [];
  const said = [];
  const records = context.phoneRecords({ api: { unlockSsh: unlock },
    invoke: async (name, args) => { sent.push([name, args].filter(part => part !== undefined)); return answer(args); },
    screens: { offer: async () => { said.push('offer'); return choice; }, say: line => said.push(line) } });
  return { records, said, sent };
}

test('after Open SSH the app offers to save the record', async () => {
  const { records, said, sent } = page({ choice: true });
  await records.api.unlockSsh({});
  await new Promise(setImmediate);
  assert.deepEqual([said, sent], [['offer'], [['record-save']]]);
  const later = page();
  await later.records.api.unlockSsh({});
  await new Promise(setImmediate);
  assert.deepEqual([later.said, later.sent], [['offer'], []]);
});

test('there is no offer when nothing was opened', async () => {
  const open = page({ unlock: async () => ({ alreadyOpen: true }) });
  await open.records.api.unlockSsh({});
  const failed = page({ unlock: async () => { throw new Error('no'); } });
  await assert.rejects(failed.records.api.unlockSsh({}), /no/);
  assert.deepEqual([open.said, failed.said], [[], []]);
});

test('every chosen file gets an answer', async () => {
  const { records, said, sent } = page({ answer: text => text === 'good' ? { value: { vinEnd: '67890AB' } } :
    { error: 'This file is not an SSH record of this app.' } });
  await records.add([{ name: 'a.json', text: async () => 'good' }, { name: 'b.json', text: async () => 'bad' }]);
  assert.deepEqual(sent, [['record-add', 'good'], ['record-add', 'bad']]);
  assert.deepEqual(said, ['a.json: added for the car with the VIN ending in 67890AB.\n' +
    'b.json: This file is not an SSH record of this app.']);
});

test('a refused save is shown', async () => {
  const { records, said } = page({ answer: () => ({ error: 'No SSH record is saved on this phone.' }) });
  await records.save();
  assert.deepEqual(said, ['No SSH record is saved on this phone.']);
});
