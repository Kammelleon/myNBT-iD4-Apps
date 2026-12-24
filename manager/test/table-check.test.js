// SPDX-License-Identifier: GPL-3.0-only
// a diesel table is installed only in a car with that engine control unit
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { identify } = require('#nbt/identify');
const { listed, PROFILES } = require('#nbt/profiles');
const { checkEngineTable } = require('#nbt/table-check');

const empty = Buffer.alloc(0);

// a head unit whose engine control unit names itself with this index; without one the reader ends with the failure
function car(index, failure = 8) {
  let program = empty;
  const session = {
    scans: 0,
    async execute(command, { stdin }) {
      const once = / --once (\d+)$/.exec(command);
      if (stdin?.length) program = stdin;
      if (!once) return { code: 0, stdout: /^cat '/.test(command) ? program : empty, stderr: empty };
      if (once[1] !== '1' || !index) return { code: failure, stdout: empty, stderr: empty };
      return { code: 0, stdout: Buffer.from('S3 0 100 ' + index + ' 0 0 0 0 0 0 0 0\n'), stderr: empty };
    },
  };
  const lines = [];
  const detect = () => { session.scans += 1; return identify(session, __filename, () => {}); };
  const check = table => checkEngineTable(session, { dids: { 12: table } }, detect, line => lines.push(line));
  return { session, lines, check };
}

test('the five DDE7 tables are read through the list, the others are not', () => {
  const tables = Object.keys(PROFILES).filter(listed);
  assert.deepEqual(tables, ['D70BX7A0', 'D72N47A0', 'D73N57A0', 'D73N57E0', 'D75BX7A0']);
  assert.ok(!listed('') && !listed(undefined) && !listed('toString'));
});

test('a petrol table is installed as before, without a scan', async () => {
  const { session, check } = car(0x0F1F70);
  await check('MEVD172');
  await check('');
  await checkEngineTable(session, undefined, assert.fail, assert.fail);
  assert.equal(session.scans, 0);
});

test('the table of another diesel is refused, the own one is asked for once', async () => {
  const { session, check } = car(0x0F1F70);
  await assert.rejects(check('D73N57E0'), /D73N57E0 is of another engine\. This car has D75BX7A0/);
  await check('D75BX7A0');
  assert.equal(session.scans, 1);
});

test('a diesel table that cannot be confirmed is not installed, and the reason is given', async () => {
  await assert.rejects(car(0).check('D70BX7A0'), /Cannot confirm .* D70BX7A0\. It did not answer\. Switch the ignition on/);
  await assert.rejects(car(0x0F9999).check('D70BX7A0'), /unknown index 0F9999\. With Not selected/);
  await assert.rejects(car(0, 7).check('D70BX7A0'), /A gauge page is reading the car right now/);
});
