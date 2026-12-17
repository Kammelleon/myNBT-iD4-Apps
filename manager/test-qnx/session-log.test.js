// SPDX-License-Identifier: GPL-3.0-only
// nbt_log on real QNX: what reaches the disk, how large it gets and that a page never waits for it
const assert = require('node:assert/strict');
const { execFileSync } = require('node:child_process');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { after, before, test } = require('node:test');
const { setTimeout: sleep } = require('node:timers/promises');
const { openManager, RAM, ROOT } = require('../tools/qnx/window');

const APP = '/var/opt/hmi/data/rw/Plugins/LogTest';
const DISK = '/mnt/share/nbt-logs-log-test';
const PAGE = RAM + '/log-test-page.log';
const program = `'${APP}/nbt_log' /nbt-log-test '${APP}' '${PAGE}' '${RAM}/log-test-reader.log' '${DISK}'`;
let manager;

before(async () => {
  manager = await openManager('session-log');
  const tools = join(ROOT, 'build/qnx/session-log/tools');
  execFileSync('python', ['-B', join(ROOT, 'tools/build/session_log.py'), tools], { stdio: 'pipe' });
  await manager.shell(`mkdir -p '${APP}' && touch '${APP}/armed'`);
  for (const name of ['nbt_log', 'test_feed']) {
    await manager.shell(`cat > '${APP}/${name}' && chmod 755 '${APP}/${name}'`, await fs.readFile(join(tools, name)));
  }
});
after(() => manager?.stop());

const start = () => manager.shell(`${program} </dev/null >/dev/null 2>&1 &`);
const signal = name => manager.shell(`slay -f -s ${name} nbt_log; true`);
const feed = (count, text) => manager.shell(`'${APP}/test_feed' /nbt-log-test ${count} '${text}'`);
const session = name => manager.shell(`cat '${DISK}/session-${name}.log' 2>/dev/null; true`);
const sizes = async () => Object.fromEntries((await manager.shell(`ls -l '${DISK}'`)).split('\n')
  .map(line => /\s(\d+) \w+ +\d+ +\S+ (session\S+)$/.exec(line)).filter(Boolean).map(([, size, name]) => [name, Number(size)]));
const running = async () => (await manager.shell('pidin -p nbt_log ar 2>/dev/null; true')).includes('/nbt-log-test');

async function until(check, what) {
  for (let tries = 0; tries < 60; tries += 1) {
    const value = await check();
    if (value) return value;
    await sleep(250);
  }
  return assert.fail('Not in time: ' + what);
}

test('lines written before and after the start reach the disk once, also when the program starts again', async () => {
  await manager.shell(`echo 'load: attempt recorded' > '${PAGE}'`);
  await feed(100, 'first');
  await start();
  await until(async () => (await session(1)).includes('first 100\n'), 'the first lines');
  assert.match(await session(1), /^load: attempt recorded\n[\s\S]*car's clock says 20\d\d-.*installed files: armed\n/);
  assert.equal((await manager.shell(`${program}; echo $?`)).trim(), '0');
  await signal('KILL');
  await until(async () => !await running(), 'the end of the program');
  await start();
  await feed(3, 'second');
  await until(async () => (await session(1)).includes('second 3\n'), 'the second lines');
  const text = await session(1);
  assert.equal(text.split('first 100\n').length, 2);
  assert.equal(text.split('attempt recorded').length, 2);
});

test('a page never waits for a program that hangs, and the lines that were left out are counted', async () => {
  await signal('STOP');
  const [, longest, dropped] = /longest (\d+) us, (\d+) dropped/.exec(await feed(3000, 'while it hangs, the page goes on'));
  assert.ok(Number(dropped) > 1000, dropped);
  assert.ok(Number(longest) < 20000, longest + ' us');
  await signal('CONT');
  await until(async () => (await session(1)).includes(`log loss source=page dropped=${dropped} total=`), 'the count');
});

test('a restart begins a new session, and a talkative one stays within its limit', async () => {
  await signal('TERM');
  await until(async () => !await running(), 'the end of the program');
  await manager.restart();
  await start();
  await feed(5000, 'a line that is long enough to fill a session sooner than a short one would, again and again');
  await until(async () => /would, again and again 5000\n$/.test(await session('1-end')), 'the last line');
  assert.match(await session(1), /^\d+\.\d+ log: the car's clock/);
  assert.ok((await session(2)).includes('second 3\n'));
  const all = await sizes();
  assert.ok(all['session-1.log'] <= 128 * 1024 && all['session-1-mid.log'] <= 140 * 1024 &&
    all['session-1-end.log'] <= 140 * 1024, JSON.stringify(all));
});

test('only five sessions are kept', async () => {
  for (let count = 0; count < 5; count += 1) {
    await signal('TERM');
    await until(async () => !await running(), 'the end of the program');
    await manager.restart();
    await start();
    await feed(1, 'visit ' + count);
    await until(async () => (await session(1)).includes('visit ' + count), 'visit ' + count);
  }
  assert.deepEqual(Object.keys(await sizes()).sort(), [1, 2, 3, 4, 5].map(number => `session-${number}.log`));
});

test('without the app the program ends, and its folder on the disk does not come back', async () => {
  await manager.shell(`rm '${APP}/nbt_log' && rm -rf '${DISK}'`);
  await feed(1, 'after the uninstall');
  await until(async () => !await running(), 'the end of the program');
  assert.equal((await manager.shell(`test -e '${DISK}' && echo yes || echo no`)).trim(), 'no');
});
