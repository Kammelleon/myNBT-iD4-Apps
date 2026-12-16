// SPDX-License-Identifier: GPL-3.0-only
// the hand-over from the old Manager to the new one, cut short at each step; the old file has to stay usable
const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { test } = require('node:test');
const { startNew, takePlace } = require('#main/manager-swap');

const sha256 = createHash('sha256').update('new').digest('hex');

async function setup(t) {
  const place = await fs.mkdtemp(join(__dirname, 'swap-'));
  t.after(() => fs.rm(place, { force: true, recursive: true }));
  const [exe, folder] = [join(place, 'My Manager.exe'), join(place, 'update')];
  const file = join(folder, '1.2.0.exe');
  await fs.mkdir(folder);
  await fs.writeFile(exe, 'old');
  await fs.writeFile(file, 'new');
  const beside = async () => (await fs.readdir(place)).filter(name => name !== 'update');
  return { exe, folder, file, beside, args: { exe, file, sha256, folder, limit: 400 } };
}

const running = new Promise(() => {});
const takeLock = async () => {};

test('the new version runs before the old file is replaced under the same name', async t => {
  const { exe, folder, file, beside, args } = await setup(t);
  let replaced;
  await startNew({ ...args, start(started, target) {
    assert.deepEqual([started, target], [file, exe]);
    replaced = fs.readFile(exe, 'utf8').then(content => {
      assert.equal(content, 'old');
      return takePlace({ exe, folder, takeLock, limit: 400 });
    });
    return { ended: running, stop: assert.fail };
  } });
  await replaced;
  assert.equal(await fs.readFile(exe, 'utf8'), 'new');
  assert.deepEqual(await beside(), ['My Manager.exe']);
});

test('a new version that ends, cannot start or stays silent is stopped and the old file stays', async t => {
  const { exe, folder, beside, args } = await setup(t);
  // left by an earlier update, it must not count as an answer
  await fs.writeFile(join(folder, 'started'), '');
  for (const [problem, message] of [['it closed again', /did not start: it closed again/],
    ['spawn EACCES', /did not start: spawn EACCES/], [null, /did not answer/]]) {
    let stopped = 0;
    const start = () => ({ ended: problem ? Promise.reject(new Error(problem)) : running,
      stop: async () => { stopped += 1; } });
    await assert.rejects(startNew({ ...args, start }), message);
    assert.equal(stopped, 1);
    assert.equal(await fs.readFile(exe, 'utf8'), 'old');
    assert.deepEqual(await beside(), ['My Manager.exe']);
  }
  // Windows refuses some files at once
  const start = () => { throw new Error('spawn UNKNOWN'); };
  await assert.rejects(startNew({ ...args, start }), /did not start: spawn UNKNOWN/);
  assert.deepEqual(await beside(), ['My Manager.exe']);
});

test('nothing starts when the copy next to the old file fails or is damaged', async t => {
  const { exe, file, beside, args } = await setup(t);
  const missing = join(exe, 'missing', 'x.exe');
  await assert.rejects(startNew({ ...args, exe: missing, start: assert.fail }), /could not be copied/);
  await fs.writeFile(file, 'bad');
  await assert.rejects(startNew({ ...args, start: assert.fail }), /damaged while it was copied/);
  assert.deepEqual(await beside(), ['My Manager.exe']);
});

test('a file that stays locked is left as it is and the new version says so', async t => {
  const { exe, folder, beside } = await setup(t);
  await fs.writeFile(exe + '.mynbt-update', 'new');
  const { rename } = fs;
  t.after(() => { fs.rename = rename; });
  let tries = 0;
  fs.rename = async (...paths) => {
    tries += 1;
    if (tries < 3) throw Object.assign(new Error('locked'), { code: 'EBUSY' });
    return rename(...paths);
  };
  await takePlace({ exe, folder, takeLock, limit: 2000 });
  assert.equal(await fs.readFile(exe, 'utf8'), 'new');
  await fs.writeFile(exe, 'old');
  await fs.writeFile(exe + '.mynbt-update', 'new');
  fs.rename = async () => { throw Object.assign(new Error('locked'), { code: 'EPERM' }); };
  await assert.rejects(takePlace({ exe, folder, takeLock, limit: 400 }), /could not replace the old one \(EPERM\)/);
  assert.equal(await fs.readFile(exe, 'utf8'), 'old');
  assert.deepEqual(await beside(), ['My Manager.exe']);
});
