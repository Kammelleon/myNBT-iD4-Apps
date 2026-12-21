// SPDX-License-Identifier: GPL-3.0-only
// nbt_xdrive as a real QNX process on a machine without a MOST bus: it has to give up by itself and say so
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { after, before, test } = require('node:test');
const { openManager, RAM, ROOT } = require('../tools/qnx/window');

const PROGRAM = RAM + '/nbt_xdrive';
const READER = RAM + '/nbt_sport';
const OUTCOME = RAM + '/xdrive-outcome';
const LIBRARIES = 'LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib:/boot/lib';
const run = args => `${LIBRARIES} ${PROGRAM} ${args}`;
const LATER = '99999999999';
const HOME = '/var/opt/hmi/data/rw/Plugins/XDrive';
const LOCK = RAM + '/mynbt-manager.lock';
let manager;

before(async () => {
  manager = await openManager('xdrive-switch');
  for (const path of [PROGRAM, READER]) {
    const file = ROOT + '/build/payload/xdrive' + path.slice(RAM.length);
    await manager.shell(`cat > ${path} && chmod 755 ${path}`, await fs.readFile(file));
  }
  await manager.shell(`mkdir -p ${HOME} && touch ${HOME}/armed`);
});
after(() => manager?.stop());

test('wrong arguments start nothing', async () => {
  for (const args of ['', 'off', 'off 1', `up ${LATER} 1`, `off soon 1`, `off ${LATER} x`, `off ${LATER} 1 2`]) {
    assert.equal((await manager.shell(`${run(args)}; echo $?`)).trim(), '2', args);
  }
  assert.equal((await manager.shell(`test -e ${OUTCOME}; echo $?`)).trim(), '1');
});

test('without the diagnostic tunnel it reports no link and ends', async () => {
  const text = await manager.shell(`${run(`off ${LATER} 41`)} 2>&1; echo "code $?"; cat ${OUTCOME}`);
  assert.match(text, /outcome=no-link\ncode 0\n41 no-link\n$/);
  assert.doesNotMatch(text, /ask=/);
});

test('it waits its turn: busy while the reader has the tunnel, and free once the reader was asked to end', async () => {
  // without demand the reader keeps the lock for ten seconds
  const text = await manager.shell(`${LIBRARIES} ${READER} 2>${RAM}/reader & reader=$!; sleep 1; ` +
    `${run(`off ${LATER} 42`)} 2>&1; kill $reader; ${run(`on ${LATER} 43`)} 2>&1; wait $reader; echo "reader $?"; cat ${OUTCOME}`);
  assert.match(text, /outcome=busy\n.*outcome=no-link\nreader 0\n43 no-link\n$/);
});

test('a moment that has passed sends nothing', async () => {
  assert.match(await manager.shell(`${run('on 1 44')} 2>&1; cat ${OUTCOME}`), /44 no-link\n$/);
});

test('Off is refused while the Manager works and once the app is on its way out, On is not', async () => {
  const outcome = async (args, id) => (await manager.shell(`${run(`${args} ${LATER} ${id}`)} 2>/dev/null; cat ${OUTCOME}`)).trim();
  await manager.shell(`mkdir ${LOCK}`);
  assert.equal(await outcome('off', 45), '45 blocked-manager');
  assert.equal(await outcome('on', 46), '46 no-link');
  await manager.shell(`rm -r ${LOCK} && rm -f ${HOME}/armed`);
  assert.equal(await outcome('off', 47), '47 blocked-manager');
  assert.equal(await outcome('on', 48), '48 no-link');
});
