// SPDX-License-Identifier: GPL-3.0-only
// slot races, compatibility and update checks against recorded phone payloads
const assert = require('node:assert/strict');
const { test } = require('node:test');
const phone = require('#nbt/phone/descriptor');
const { SLOT_INFO, SLOT_LOADED, SLOT_FILE, PLUGIN, RT } = require('#nbt/phone/paths');
const { posixCksum } = require('#nbt/cksum');
const { payload, scenarios } = require('./fixtures/phone-sequences.json');

const quiet = () => {};
const files = payload.manifest.files.map((entry, i) => ({ ...entry, data: Buffer.from(payload.data[i], 'base64') }));
const answer = (value = '', code = 0) => ({ code, stdout: Buffer.from(value), stderr: Buffer.alloc(0) });

function simulate(change) {
  const calls = [];
  const remote = phone.remote({
    async execute(cmd) {
      calls.push(cmd);
      const override = change(cmd, calls);
      if (override) return override;
      const row = scenarios.update.calls.find(([text]) => text === cmd);
      assert.ok(row, cmd);
      return answer(Buffer.from(row[3], 'base64'), row[2]);
    },
  });
  return { calls, run: options => phone.install(remote, 'v', files, quiet, quiet, options) };
}

test('unsupported platforms and NbtAad stop before package writes', async () => {
  for (const info of ['QNX arm 6.5.0', 'QNX x86pc 6.6.0', 'Linux x86 6.5', null]) {
    const { calls, run } = simulate(cmd => {
      if (info && cmd.startsWith('uname')) return answer(info);
      if (!info && cmd.includes('NbtAad')) return answer();
    });
    await assert.rejects(run(), info ? /QNX 6.5 x86/ : /Remove NbtAad/);
    assert.ok(calls.every(cmd => /^(test|uname)/.test(cmd)));
  }
});

test('missing information blocks writes and the loaded record protects a live slot', async () => {
  const slots = `test -d '${RT}/slot-a' -o -d '${RT}/slot-b'`;
  const unknown = simulate(cmd => cmd.includes(SLOT_INFO) ? answer('', 1) : cmd === slots ? answer() : undefined);
  await assert.rejects(unknown.run(), /Cannot identify/);
  assert.ok(!unknown.calls.some(cmd => cmd.startsWith('mkdir')));
  const loaded = simulate(cmd => {
    if (cmd.includes(SLOT_INFO)) return answer('', 1);
    if (cmd.includes(SLOT_LOADED)) return answer('a 123-456');
  });
  await assert.rejects(loaded.run({ slot: 'a' }), /running phone slot/);
});

test('a package without slots, as older versions installed it, can be upgraded', async () => {
  const slots = `test -d '${RT}/slot-a' -o -d '${RT}/slot-b'`;
  const { calls, run } = simulate(cmd => cmd.includes(SLOT_INFO) ? answer('', 1) : cmd === slots ? answer('', 1) : undefined);
  const outcome = await run().then(() => null, error => error);
  assert.ok(!/Cannot identify/.test(outcome?.message ?? ''), outcome?.message);
  assert.ok(calls.includes(slots));
});

test('a loader choice after the initial read aborts before changing slot contents', async () => {
  const { calls, run } = simulate((cmd, sent) => {
    if (cmd.includes(SLOT_INFO) && sent.some(text => text.includes('&& touch'))) return answer('running=b');
    if (cmd.startsWith('rm -f') && cmd.includes('/installing')) return answer();
  });
  await assert.rejects(run(), /target phone slot is running/);
  assert.match(calls.at(-1), /rm -f .*slot-b\/installing/);
  assert.ok(!calls.some(cmd => cmd.includes('unproven') || cmd.includes('cat >')));
});

test('failed final loader verification keeps the slot locked and unselected', async () => {
  const { calls, run } = simulate((cmd, sent) => {
    if (cmd.startsWith('cksum') && cmd.includes(PLUGIN) && sent.indexOf(cmd) !== sent.length - 1) return answer();
    if (cmd.endsWith('/version.tmp\'') && cmd.startsWith("cat '")) return answer('v\n');
  });
  await assert.rejects(run(), /loader verification/);
  assert.ok(!calls.some(cmd => cmd.includes(SLOT_FILE + '.tmp') || /^rm -f .*installing/.test(cmd)));
});

function check(boot, mismatch, complete = true) {
  const remote = phone.remote({
    async execute(cmd) {
      if (cmd.includes(SLOT_INFO)) return answer('running=a\nselected=' + boot);
      if (cmd.includes('/version')) return answer('v');
      if (cmd.includes('/installing')) return answer('', complete ? 0 : 1);
      if (cmd.includes(SLOT_FILE + "'")) return answer('b');
      if (cmd.startsWith('test -d')) return answer();
      if (!cmd.startsWith('cksum')) return answer('', 1);
      return answer(files.map(({ target, data }) => {
        const path = target.replace('{slot}', RT + '/slot-b');
        return [path.includes(mismatch) ? -1 : posixCksum(data), data.length, path].join(' ');
      }).join('\n'));
    },
  });
  return phone.checkUpdate(remote, { providers: 'v', files }, quiet);
}

test('only a complete matching pending build is current, fallback enables repair', async () => {
  assert.equal((await check('a')).current, true);
  assert.equal((await check('b')).current, false);
  assert.equal((await check('a', 'libNbtAndroidAuto.so')).current, false);
  assert.equal((await check('a', 'native_service')).current, false);
  assert.equal((await check('a', undefined, false)).current, false);
});
