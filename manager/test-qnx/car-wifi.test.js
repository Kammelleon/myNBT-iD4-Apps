// SPDX-License-Identifier: GPL-3.0-only
// the car's own Wi-Fi, read with real QNX commands
const assert = require('node:assert/strict');
const { after, before, test } = require('node:test');
const { KEPT, RUNNING, SSH_CHOICE } = require('#nbt/phone/wifi');
const { openManager } = require('../tools/qnx/window');

let manager;
before(async () => {
  manager = await openManager('car-wifi');
  await manager.shell("mkdir -p '/var/opt/hmi/data/rw/NbtAndroidAutoRT'");
  await manager.connect();
});
after(() => manager?.stop());

const save = (path, name) => manager.shell(`echo 'ssid ${name}' > '${path}'; echo 'passphrase abcdefgh' >> '${path}'`);

test('none, then off, then on with SSH on port 8000', async () => {
  assert.equal(await manager.call('wifi'), null);
  await save(KEPT, 'BMW 12345');
  let wifi = await manager.call('wifi');
  assert.deepEqual([wifi.name, wifi.password, wifi.on, wifi.ssh], ['BMW 12345', 'abcdefgh', false, false]);
  await save(RUNNING, 'BMW 54321');
  await manager.shell(`echo 1 > '${SSH_CHOICE}'`);
  wifi = await manager.call('wifi');
  assert.deepEqual([wifi.name, wifi.on, wifi.ssh], ['BMW 54321', true, true]);
});
