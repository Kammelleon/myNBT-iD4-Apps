// SPDX-License-Identifier: GPL-3.0-only
// exercise Shift light installation with a fake phone package
const assert = require('node:assert/strict');
const { resolve } = require('node:path');
const { test } = require('node:test');
const { discoverApps } = require('#main/apps');
const { RT } = require('#nbt/phone/paths');

const app = discoverApps(resolve(__dirname, '../..')).get('shift-light');
const flag = RT + '/shift-light';

class Fake {
  constructor(phone) {
    this.phone = phone;
    this.flag = null;
  }

  async read(command) {
    if (command === `test -f '${flag}'`) return { code: this.flag ? 0 : 1 };
    if (command.startsWith('test ') && command.includes('NbtAndroidAuto.manifest')) {
      return { code: this.phone ? 0 : 1 };
    }
    if (command.startsWith('test ') && command.includes('nbt_cluster')) {
      return { code: this.phone ? 0 : 1 };
    }
    return { code: 1, stdout: Buffer.alloc(0) };
  }

  async put(contents, path, mode) {
    assert.equal(path, flag);
    assert.equal(mode, '600');
    this.flag = contents.toString();
  }

  async run(command) {
    assert.equal(command, `rm -f '${flag}'`);
    this.flag = null;
  }
}

test('Shift light requires a complete phone package and preserves an existing flag on update', async () => {
  assert.equal(app.name, 'Shift light');
  assert.match(app.restartNote, /next start/);
  const headUnit = new Fake(false);
  const log = () => {};
  await assert.rejects(app.install(headUnit, null, null, log), /CarPlay or Android Auto/);
  assert.equal(headUnit.flag, null);
  headUnit.phone = true;
  assert.equal((await app.install(headUnit, null, null, log)).installed, true);
  assert.equal(headUnit.flag, 'mode=light\nstart=4800\nstep=400\ncue=6000\nhysteresis=150\nstale_ms=400\n');
  headUnit.flag = 'mode=listen\n';
  await app.install(headUnit, null, null, log);
  assert.equal(headUnit.flag, 'mode=listen\n');
  assert.equal((await app.uninstall(headUnit, log)).installed, false);
  assert.equal(headUnit.flag, null);
});
