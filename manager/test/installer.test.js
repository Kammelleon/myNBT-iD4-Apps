// SPDX-License-Identifier: GPL-3.0-only
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { dirname, join } = require('node:path');
const { test } = require('node:test');
const { InstallError } = require('#nbt/errors');
const { posixCksum } = require('#nbt/cksum');
const { LOGGER } = require('#nbt/page-logs');
const { BoostAndTorqueNbt } = require('#boost/remote');
const { DIRECTORY, FILES, FRAMEWORK, LIBRARY, LOG, LOGS, MANIFEST, PROOFS, READER, READER_RUN, STOP, readerCommand } =
  require('#boost/paths');
const app = require('#boost/descriptor');
const { FakeHeadUnit } = require('#tools/fake-head-unit');
const { elf, fakePayload } = require('#tools/fake-payload');
const N55 = { 12: 'MEVD172' };

async function setup(t) {
  const root = await fs.mkdtemp(join(__dirname, 'head-unit-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  const fake = new FakeHeadUnit(join(root, 'car'));
  const nbt = new BoostAndTorqueNbt(fake);
  const payload = join(root, 'payload');
  await fake.seed();
  await fakePayload(payload);
  const { providers, files } = await app.loadPayload(payload, true);
  const lines = [];
  const log = line => lines.push(line);
  const install = () => app.install(nbt, providers, files, log, undefined, { dids: N55 });
  const output = join(root, 'logs');
  return { fake, nbt, providers, files, lines, log, install, output };
}

async function absent(path) {
  await assert.rejects(fs.stat(path), { code: 'ENOENT' });
}

test('install, uninstall and command scope', async t => {
  const { fake, nbt, files, install, log } = await setup(t);
  await install();
  for (const [name, data] of Object.entries(files)) {
    const path = fake.path(DIRECTORY + '/' + name);
    assert.deepEqual(await fs.readFile(path), data);
    if (process.platform !== 'win32') {
      assert.equal((await fs.stat(path)).mode & 0o777, [LIBRARY, READER, LOGGER].includes(name) ? 0o755 : 0o644);
    }
  }
  if (process.platform !== 'win32') assert.equal((await fs.stat(fake.path(DIRECTORY))).mode & 0o777, 0o755);
  assert.deepEqual(fake.sent.filter(command => command.startsWith('cat >')),
    [...FILES.filter(name => name !== MANIFEST), READER, LOGGER, MANIFEST, 'dids', 'dids.sgbd', 'armed']
      .map(name => "cat > '" + DIRECTORY + '/' + name + ".tmp'"));
  assert.ok(fake.sent.at(-1).endsWith("'" + DIRECTORY + "/armed'"));
  const start = fake.sent.length;
  await app.uninstall(nbt, log);
  assert.equal(fake.sent.slice(start).find(command => command.startsWith('rm ')), "rm -f '" + DIRECTORY + "/armed'");
  assert.deepEqual(fake.sent.slice(-2), ["rm -r '" + DIRECTORY + "'", "rm -rf '" + LOGS.DISK + "'"]);
  await absent(fake.path(DIRECTORY));

  for (const command of fake.sent) {
    for (const [, path] of command.matchAll(/'(\/[^']*)'/g)) {
      if (Object.values(FRAMEWORK).includes(path)) assert.match(command, /^(cat|cksum) /);
      else if (path === READER_RUN) assert.equal(command, "rm -f '" + READER_RUN + "'");
      else if (path === STOP) assert.match(command, /^(test -d|mkdir) /);
      else if (path === LOGS.DISK) assert.match(command, /^rm -rf /);
      else assert.ok(path === DIRECTORY || path.startsWith(DIRECTORY + '/'), command);
    }
  }
  const length = fake.sent.length;
  await assert.rejects(nbt.run("rm -f '/opt/hmi/lib/libAppFramework.A.so'"), InstallError);
  assert.equal(fake.sent.length, length);
});

test('reinstall clears disabled and attempt markers', async t => {
  const { fake, install } = await setup(t);
  await install();
  for (const name of ['disabled', 'attempt', 'attempt.tmp', 'disabled.tmp']) {
    await fs.writeFile(fake.path(DIRECTORY + '/' + name), '');
  }
  await install();
  assert.deepEqual((await fs.readdir(fake.path(DIRECTORY))).sort(),
    [...FILES, READER, LOGGER, 'dids', 'dids.sgbd', 'armed'].sort());
});

test('an unsupported engine table leaves the installed app untouched', async t => {
  const { fake, nbt, providers, files, log, install } = await setup(t);
  await install();
  const sent = fake.sent.length;
  await assert.rejects(app.install(nbt, providers, files, log, () => {}, { dids: { 12: 'GSB231' } }),
    /Unknown engine control unit table/);
  assert.equal(fake.sent.length, sent);
  assert.deepEqual((await fs.readdir(fake.path(DIRECTORY))).sort(),
    [...FILES, READER, LOGGER, 'dids', 'dids.sgbd', 'armed'].sort());
});

test('boost reader exits, output and RAM records', async t => {
  const { fake, nbt, install, output, log, lines } = await setup(t);
  await assert.rejects(app.runReader(nbt, output, null, log), InstallError);
  await install();
  assert.equal(await app.runReader(nbt, output, null, log), 5);
  assert.equal(fake.sent.at(-1), readerCommand());
  assert.ok(lines.includes('reader --once --verbose'));
  assert.ok(lines.includes('exit 5: timeout, refusal or implausible pressure'));
  const saved = (await fs.readdir(output)).find(name => /^nbt-boost-once-\d{6}\.txt$/.test(name));
  assert.match(await fs.readFile(join(output, saved), 'utf8'), /^reader --once --verbose[\s\S]+pressure\n$/);
  await app.runReader(nbt, output, 60, log);
  assert.ok(lines.includes('reader --seconds 60'));
  await assert.rejects(nbt.run(readerCommand(61)), InstallError);
  await fs.writeFile(fake.path('/fs/ram3/boost-and-torque-boost'), '7 123456 1000 123000 1013\n');
  await app.status(nbt, log);
  assert.ok(lines.includes('boost-and-torque-boost = 7 123456 1000 123000 1013'));
  assert.ok(lines.includes('boost-and-torque-want = absent'));
  await app.uninstall(nbt, log);
  await absent(fake.path(READER_RUN));
});

test('speed names and levels, invalid stored value, reinstall back to normal and cleanup', async t => {
  const { fake, nbt, install, log, lines } = await setup(t);
  await install();
  const speed = fake.path(DIRECTORY + '/speed');
  for (const [value, expected] of [['1', 1], ['2', 2], ['3', 3], ['slow', 1], ['normal', 2], ['fast', 3]]) {
    await app.setSpeed(nbt, value, log);
    assert.equal(await fs.readFile(speed, 'utf8'), expected + '\n');
  }
  assert.equal(lines.at(-1), 'speed = 3 (fast)');
  assert.ok(fake.sent.includes("cat > '" + DIRECTORY + "/speed.tmp'"));
  await install();
  await absent(speed);
  await app.status(nbt, log);
  assert.equal(lines.at(-2), 'speed = 2 (normal)');
  await fs.writeFile(speed, '3');
  await app.status(nbt, log);
  assert.equal(lines.at(-2), 'speed = 2 (normal)');
  await fs.writeFile(speed + '.tmp', '');
  await app.uninstall(nbt, log);
  await absent(fake.path(DIRECTORY));
});

test('speed requires a valid level and an existing app', async t => {
  const { fake, nbt, log } = await setup(t);
  await assert.rejects(app.setSpeed(nbt, undefined, log), InstallError);
  await assert.rejects(app.setSpeed(nbt, '4', log), InstallError);
  assert.deepEqual(fake.sent, []);
  await assert.rejects(app.setSpeed(nbt, 1, log), /Install BoostAndTorque before setting its speed/);
  await absent(fake.path(DIRECTORY));
});

test('missing symbol is read-only', async t => {
  const { fake, install } = await setup(t);
  await fs.writeFile(fake.path(FRAMEWORK['libCoreFramework.A.so']), elf([], ['core_export']));
  await assert.rejects(install(), /Missing framework symbols: core_export/);
  await absent(fake.path(DIRECTORY));
  assert.ok(fake.sent.every(command => /^(cat|cksum) /.test(command)));
});

test('read-back failure leaves manifest and armed marker absent', async t => {
  const { fake, nbt, install, log } = await setup(t);
  await install();
  fake.corrupt = 'BoostAndTorque.xml';
  await assert.rejects(install(), /Read-back mismatch/);
  await absent(fake.path(DIRECTORY + '/' + MANIFEST));
  await absent(fake.path(DIRECTORY + '/armed'));
  // the window shows it as Incomplete, with Reinstall and Uninstall
  const state = await app.status(nbt, log);
  assert.equal(state.installed, true);
  assert.equal(state.flags.armed, false);
  delete fake.corrupt;
  await app.uninstall(nbt, log);
  await absent(fake.path(DIRECTORY));
});

test('the log in memory, the one before it and the sessions on the disk are saved', async t => {
  const { fake, nbt, install, output, log } = await setup(t);
  await install();
  await assert.rejects(app.saveLogs(nbt, output, log), /logs unavailable/);
  const put = async (path, text) => {
    await fs.mkdir(dirname(fake.path(path)), { recursive: true });
    await fs.writeFile(fake.path(path), text);
  };
  const saved = name => fs.readFile(join(output, 'boost-and-torque-' + name + '.log'), 'utf8');
  await put(LOG, 'later\n');
  await app.saveLogs(nbt, output, log);
  assert.deepEqual(await fs.readdir(output), ['boost-and-torque-page.log']);
  await put(LOG + '.old', 'earlier\n');
  await put(LOGS.READER, 'nbt_boost: requests=39\n');
  await put(LOGS.DISK + '/session-1.log', 'begin\n');
  await put(LOGS.DISK + '/session-1-mid.log', 'middle\n');
  await put(LOGS.DISK + '/session-1-end.log', 'end\n');
  await put(LOGS.DISK + '/session-3.log', 'old\n');
  await app.saveLogs(nbt, output, log);
  assert.equal(await saved('page'), 'earlier\nlater\n');
  assert.equal(await saved('reader'), 'nbt_boost: requests=39\n');
  assert.match(await saved('session-1'), /^begin\n---.*---\nmiddle\nend\n$/);
  assert.equal(await saved('session-3'), 'old\n');
  await app.uninstall(nbt, log);
  await absent(fake.path(LOGS.DISK));
});

test('framework validates POSIX checksums, retries three reads and rejects oversized reports', async () => {
  assert.equal(posixCksum(Buffer.from('123456789')), 930766865);
  const path = FRAMEWORK['libAppFramework.A.so'];
  const bytes = elf(['app_export']);
  const checksum = Buffer.from(posixCksum(bytes) + ' ' + bytes.length + ' ' + path + '\n');
  let reads = 0;
  let reported = checksum;
  let goodOnThird = true;
  const nbt = new BoostAndTorqueNbt({
    async execute(command, options) {
      if (command.startsWith('cksum ')) return { stdout: reported };
      assert.equal(options.timeout, 300);
      assert.equal(options.maxOutput, 64 * 1024 * 1024);
      reads += 1;
      return { stdout: goodOnThird && reads === 3 ? bytes : Buffer.alloc(1) };
    },
  });
  assert.deepEqual(await nbt.frameworkLibrary('libAppFramework.A.so'), bytes);
  assert.equal(reads, 3);
  goodOnThird = false;
  await assert.rejects(nbt.frameworkLibrary('libAppFramework.A.so'), /Could not read framework library completely/);
  assert.equal(reads, 6);
  reported = Buffer.from('0 67108865 ' + path + '\n');
  await assert.rejects(nbt.frameworkLibrary('libAppFramework.A.so'), /Invalid checksum/);
  assert.equal(reads, 6);
});

// Unlike the Python installer, install also removes a refresh setting left by an older version,
// so the page always runs at the normal rate.
// The stop marker, the display proof markers, the log program, the units setting and the style came after the Python installer;
// the fixture checks everything else.
const pythonSteps = entries => entries.filter(([command]) => !command.includes("'" + STOP + "'") &&
  !command.includes('/dids.sgbd') &&
  !command.includes('/' + LOGGER) && !command.includes("'" + LOGS.DISK + "'") && !command.includes(LOG + '.old') &&
  ![...PROOFS, 'units', 'units.tmp', 'style', 'style.tmp'].some(name => command.includes("'" + DIRECTORY + '/' + name + "'")));

function withNormalSpeed(sequence) {
  const after = sequence.findIndex(([command]) => command === "rm -f '" + DIRECTORY + "/attempt.tmp'");
  const removals = ['speed', 'speed.tmp'].map(name => ["rm -f '" + DIRECTORY + '/' + name + "'", sequence[after][1]]);
  return [...sequence.slice(0, after + 1), ...removals, ...sequence.slice(after + 1)];
}

test('remote command and stdin sequences equal the Python fixture', async t => {
  const fixturePath = join(__dirname, 'fixtures', 'python-sequences.json');
  const expected = JSON.parse(await fs.readFile(fixturePath, 'utf8'));
  const flows = {
    check: ({ nbt, providers, log }) => app.check(nbt, providers, log),
    install: ({ install }) => install(),
    uninstall: ({ nbt, log }) => app.uninstall(nbt, log),
    'uninstall-absent': ({ nbt, log }) => app.uninstall(nbt, log),
    'speed-1': ({ nbt, log }) => app.setSpeed(nbt, 1, log),
    'speed-2': ({ nbt, log }) => app.setSpeed(nbt, 2, log),
    'speed-3': ({ nbt, log }) => app.setSpeed(nbt, 3, log),
    status: ({ nbt, log }) => app.status(nbt, log),
    logs: ({ nbt, output, log }) => app.saveLogs(nbt, output, log),
    'boost-once': ({ nbt, output, log }) => app.runReader(nbt, output, null, log),
    'boost-run-60': ({ nbt, output, log }) => app.runReader(nbt, output, 60, log),
  };
  assert.deepEqual(Object.keys(expected).sort(), Object.keys(flows).sort());
  for (const [name, run] of Object.entries(flows)) {
    await t.test(name, async flow => {
      const context = await setup(flow);
      if (!['check', 'install', 'uninstall-absent'].includes(name)) {
        await context.install();
        await fs.writeFile(context.fake.path(LOG), 'fake page log\n');
      }
      context.fake.entries.length = 0;
      await run(context);
      assert.deepEqual(pythonSteps(context.fake.entries),
        name === 'install' ? withNormalSpeed(expected.install) : expected[name]);
    });
  }
});
