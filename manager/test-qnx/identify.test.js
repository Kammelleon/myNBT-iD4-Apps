// SPDX-License-Identifier: GPL-3.0-only
// Detect control units against real QNX commands, on a machine without the car's MOST library
const assert = require('node:assert/strict');
const { after, before, test } = require('node:test');
const { openManager } = require('../tools/qnx/window');

let manager;

before(async () => { manager = await openManager('identify'); });
after(() => manager?.stop());

test('the reader starts with the library path and its MOST messages reach the log', async () => {
  await manager.connect();
  const { units, stopped } = await manager.call('identify');
  const reads = manager.sent.filter(entry => entry.command.includes(' --once '));
  assert.equal(reads.length, 1, JSON.stringify(reads));
  assert.match(reads[0].command, /^LD_LIBRARY_PATH=\/opt\/sys\/lib:\/lib:\/usr\/lib \/fs\/ram3\/ecu-identify --once 1$/);
  // without the car's library the link cannot start: exit 3, and the scan keeps the list with every unit not read
  assert.equal(reads[0].code, 3, reads[0].stderr);
  assert.match(stopped, /exit 3/);
  assert.deepEqual(units.map(unit => unit.status), ['skipped', 'skipped', 'skipped', 'skipped', 'skipped']);
  assert.match(JSON.stringify(manager.lines), /nbt_identify 12: \[DsiClient\] dlopen\(\/opt\/sys\/lib\/libsys_dsi_colibry\.so\.3\)/);
  assert.equal(await manager.shell("test -e /fs/ram3/ecu-identify && echo yes || echo no"), 'no\n');
});
