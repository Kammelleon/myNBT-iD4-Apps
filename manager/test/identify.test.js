// SPDX-License-Identifier: GPL-3.0-only
// control unit identification against a pretend head unit shell
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { identify, parseRecord } = require('#nbt/identify');
const { profilesFor } = require('#nbt/profiles');

const record = (channel, raw, refused = 0) => {
  const pairs = Array.from({ length: 5 }, (_, i) => i === channel && raw !== null ? '1234 ' + raw : '0 0');
  return 'S3 ' + refused + ' ' + pairs.join(' ') + '\n';
};

function headUnit(answers, failing = /^$/) {
  const files = new Map();
  const commands = [];
  const reply = (command, check, code, stdout = '', stderr = '') => {
    if (check && code !== 0) throw new Error('Command failed (' + code + '): ' + command);
    return { code, stdout: Buffer.from(stdout), stderr: Buffer.from(stderr) };
  };
  const session = {
    async execute(command, { stdin, check }) {
      commands.push(command);
      if (failing.test(command)) return reply(command, check, 1);
      const write = /^cat > '(.+)'$/.exec(command);
      if (write) { files.set(write[1], stdin); return reply(command, check, 0); }
      const read = /^cat '(.+)'$/.exec(command);
      if (read) return { code: 0, stdout: files.get(read[1]), stderr: Buffer.alloc(0) };
      const once = / --once (\d+)$/.exec(command);
      if (once) {
        const [code, text] = answers[Math.log2(Number(once[1]))] ?? [8, ''];
        return reply(command, check, code, text, 'nbt_sport reader exit mode=once code=' + code + '\n');
      }
      if (/^chmod|^rm/.test(command)) return reply(command, check, 0);
      throw new Error('unexpected ' + command);
    },
  };
  return { session, commands };
}

async function binary(t) {
  const folder = await fs.mkdtemp(join(__dirname, 'identify-'));
  t.after(() => fs.rm(folder, { force: true, recursive: true }));
  const path = join(folder, 'nbt_identify');
  await fs.writeFile(path, 'program');
  return path;
}

test('names known units, keeps unknown indexes and tells silent units from refusing ones', async t => {
  const { session, commands } = headUnit({
    0: [0, record(0, 0x0F13F0)], 1: [0, record(1, 0x0F99A0)], 3: [0, record(3, null, 8)],
  });
  const lines = [];
  const { units, stopped } = await identify(session, await binary(t), line => lines.push(line));
  assert.equal(stopped, undefined);
  assert.deepEqual(units.map(unit => unit.status), ['known', 'unknown', 'none', 'refused', 'none']);
  assert.ok(lines.includes('DSC: answered with a refusal to the F150 read'), lines.join('\n'));
  assert.ok(lines.includes('Detection 1 of 5: asking Engine (12) for F150.'));
  assert.equal(lines.at(-1), 'Detection finished: known 1, unknown 1, refused 1, no answer 2, not read 0.');
  assert.equal(units[0].table, 'MEVD172');
  assert.equal(units[0].engine, 'N55');
  assert.equal(units[1].index, '0F99A0');
  assert.ok(lines.includes('Engine: MEVD17.2 (N55), index 0F13F0'));
  assert.ok(commands.includes('LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib /fs/ram3/ecu-identify --once 1'));
  assert.equal(commands.at(-1), "rm -f '/fs/ram3/ecu-identify' '/fs/ram3/ecu-identify.tmp'");
});

test('a missing downstream reply leaves only that unit unanswered and starts fresh readers', async t => {
  const { session, commands } = headUnit({
    0: [0, record(0, 0x0F1910)], 1: [0, record(1, 0x0F14B0)], 2: [10, ''],
    3: [0, record(3, 0x0F1BD0)], 4: [0, record(4, 0x0F1650)],
  });
  const lines = [];
  const { units, stopped } = await identify(session, await binary(t), line => lines.push(line));
  assert.equal(stopped, undefined);
  assert.deepEqual(units.map(unit => unit.table), ['MEVD172Y', 'GSB231', undefined, 'DSC_10', 'ICM_25']);
  assert.equal(units[2].status, 'none');
  assert.ok(lines.includes('Transfer case: no answer'));
  assert.equal(lines.at(-1), 'Detection finished: known 4, unknown 0, refused 0, no answer 1, not read 0.');
  const reads = commands.filter(command => command.includes('--once'));
  assert.deepEqual(reads.map(command => command.split(' ').at(-1)), ['1', '2', '4', '8', '16', '4']);
});

test('a unit that missed one question is named by the second one, and a silent car is asked once', async t => {
  const answers = { 0: [0, record(0, 0x0F1FA0)], 1: [0, record(1, 0x0F14B8)], 3: [0, record(3, 0x0F1BD0)], 4: [0, record(4, 0x0F1650)] };
  let asked = 0;
  Object.defineProperty(answers, 2, { get: () => ++asked === 1 ? [10, ''] : [0, record(2, 0x0F1480)] });
  const lines = [];
  const { units, stopped } = await identify(headUnit(answers).session, await binary(t), line => lines.push(line));
  assert.equal(stopped, undefined);
  assert.equal(units[2].table, 'LMV_01');
  assert.ok(lines.includes('Transfer case: xDrive, index 0F1480 (asked twice)'));
  assert.equal(lines.at(-1), 'Detection finished: known 5, unknown 0, refused 0, no answer 0, not read 0.');
  const silent = headUnit({});
  await identify(silent.session, await binary(t), () => {});
  assert.equal(silent.commands.filter(command => command.includes('--once')).length, 5);
});

test('a gearbox that stays silent while the engine and DSC answer is a manual one', async t => {
  const program = await binary(t);
  const car = { 0: [0, record(0, 0x0F13F0)], 2: [0, record(2, 0x0F1480)], 3: [0, record(3, 0x0F1BD0)], 4: [0, record(4, 0x0F1650)] };
  const gearbox = async answers => {
    const lines = [];
    const { units, stopped } = await identify(headUnit(answers).session, program, line => lines.push(line));
    assert.equal(stopped, undefined);
    return { status: units[1].status, lines, units };
  };
  const manual = await gearbox(car);
  assert.equal(manual.status, 'manual');
  assert.ok(manual.lines.includes('Gearbox: manual, no control unit answers (asked three times)'));
  assert.equal(manual.lines.at(-1), 'Detection finished: known 4, unknown 0, refused 0, no answer 1, not read 0.');
  const temperatures = require('../../apps/engine-temperatures/installer/channels');
  const found = temperatures.fromProfile(profilesFor(manual.units));
  assert.deepEqual(found.settings, { 12: 'MEVD172', 18: 'manual' });
  assert.equal(found.name + '|' + found.table, 'MEVD17.2, manual gearbox|MEVD172, manual');
  // an automatic that answers late, a refusal, a busy tunnel and a car that is half asleep are no manual
  const third = last => {
    let asked = 0;
    return Object.defineProperty({ ...car }, 1, { get: () => ++asked < 3 ? [8, ''] : last });
  };
  assert.equal((await gearbox(third([0, record(1, 0x0F14B0)]))).status, 'known');
  assert.equal((await gearbox(third([7, '']))).status, 'none');
  assert.equal((await gearbox({ ...car, 1: [0, record(1, null, 2)] })).status, 'refused');
  assert.equal((await gearbox({ ...car, 0: [8, ''] })).status, 'none');
  assert.equal((await gearbox({ ...car, 3: [10, ''] })).status, 'none');
});

test('a stop while asking again keeps every unit of the first round', async t => {
  let asked = 0;
  const answers = { 0: [0, record(0, 0x0F1910)], 1: [0, record(1, 0x0F14B0)], 3: [0, record(3, 0x0F1BD0)], 4: [0, record(4, 0x0F1650)] };
  Object.defineProperty(answers, 2, { get: () => ++asked === 1 ? [8, ''] : [7, ''] });
  const { units, stopped } = await identify(headUnit(answers).session, await binary(t), () => {});
  assert.equal(stopped, undefined);
  assert.deepEqual(units.map(unit => unit.status), ['known', 'known', 'none', 'known', 'known']);
});

test('stops when another reader holds the tunnel, keeps what it read and still removes the program', async t => {
  const { session, commands } = headUnit({ 0: [7, ''] });
  const locked = await identify(session, await binary(t), () => {});
  assert.match(locked.stopped, /gauge page is reading/);
  assert.equal(commands.filter(c => c.includes('--once')).length, 1);
  assert.deepEqual(locked.units.map(unit => unit.status), ['skipped', 'skipped', 'skipped', 'skipped', 'skipped']);
  assert.equal(commands.at(-1), "rm -f '/fs/ram3/ecu-identify' '/fs/ram3/ecu-identify.tmp'");
  for (const [answer, error] of [[[3, ''], /exit 3/], [[5, ''], /exit 5/], [[9, ''], /exit 9/], [[0, 'MOST noise'], /unreadable/]]) {
    const broken = headUnit({ 0: [0, record(0, 0x0F13F0)], 1: answer });
    const lines = [];
    const { units, stopped } = await identify(broken.session, await binary(t), line => lines.push(line));
    assert.match(stopped, error);
    assert.ok(lines.includes(stopped));
    assert.deepEqual(units.map(unit => unit.status), ['known', 'skipped', 'skipped', 'skipped', 'skipped']);
    assert.equal(units[0].table, 'MEVD172');
    assert.equal(broken.commands.filter(command => command.includes('--once')).length, 2);
  }
});

test('a failed upload never starts a reader and the files are removed', async t => {
  for (const step of [/^chmod/, /^cat > /]) {
    const { session, commands } = headUnit({}, step);
    await assert.rejects(identify(session, await binary(t), () => {}), /Command failed/);
    assert.ok(!commands.some(command => command.includes('--once')));
    assert.equal(commands.at(-1), "rm -f '/fs/ram3/ecu-identify' '/fs/ram3/ecu-identify.tmp'");
  }
  const lines = [];
  const removal = headUnit({}, /^rm/);
  await identify(removal.session, await binary(t), line => lines.push(line));
  assert.ok(lines.includes('Could not remove /fs/ram3/ecu-identify (exit 1).'));
});

test('refuses malformed records', () => {
  assert.equal(parseRecord('S3 0 1 2\n', 0), null);
  assert.equal(parseRecord('S2 ' + record(0, 1).slice(3), 0), null);
  assert.equal(parseRecord(record(0, 'x'), 0), null);
  assert.deepEqual(parseRecord(record(2, 0x0F1480), 2), { index: '0F1480' });
  // a fourth byte after the index does not change it, as in the fault reader
  assert.deepEqual(parseRecord(record(1, 0x0F13F007), 1), { index: '0F13F0' });
});
