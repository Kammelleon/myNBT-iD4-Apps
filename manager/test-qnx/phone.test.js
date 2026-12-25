// SPDX-License-Identifier: GPL-3.0-only
// every operation on the CarPlay and Android Auto package, against real QNX commands and real releases
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { join } = require('node:path');
const { after, before, test } = require('node:test');
const { HMI, PLUGIN, RT, UPDATE, SLOT_INFO, SLOT_LINK, SLOT_LOADED } = require('#nbt/phone/paths');
const { RESET_COMMAND } = require('#nbt/restart');
const { openManager, ROOT } = require('../tools/qnx/window');

const ID = 'android-auto-and-carplay';
const folder = process.env.NBT_PHONE_PACKAGES ?? ROOT + '/build/phone-packages';
const names = fs.existsSync(folder) ? fs.readdirSync(folder).filter(name => name.endsWith('.zip')).sort().slice(-2) : [];
const [older, newer] = names.map(name => name.slice(0, -'.zip'.length));
const packages = Object.fromEntries(names.map(name => [name.slice(0, -'.zip'.length), fs.readFileSync(`${folder}/${name}`)]));
let manager;

const operate = (operation, more) => manager.operate(ID, operation, more);
const status = async () => (await manager.connect())[ID];
const slotOf = (state, name) => state.slots.find(({ slot }) => slot === name);

// what the package's loader leaves behind once it has started a slot and the slot has proven itself
async function start(slot) {
  await manager.restart();
  await manager.shell(`rm -f ${RT}/slot-${slot}/unproven && ln -s ${RT}/slot-${slot} ${SLOT_LINK} && ` +
    `echo "selected=${slot}\nrunning=${slot}" > ${SLOT_INFO} && echo ${slot} > ${SLOT_LOADED}`);
}

before(async () => {
  assert.equal(names.length, 2, 'Put two release packages of the phone project into ' + folder);
  manager = await openManager('phone', { packages });
  await manager.shell('rm -rf /fs/ram3/*; echo x > /opt/mm/bin/NmeCmdLine && chmod 755 /opt/mm/bin/NmeCmdLine && ' +
    'echo x > /opt/mm/lib/cinemo/cinemo_classes.xml');
});
after(() => manager?.stop());

test('the first install, and no second one before the restart', async () => {
  assert.equal((await status()).installed, false);
  const state = await operate('install', { version: older });
  assert.equal(state.selected, 'a');
  assert.equal(slotOf(state, 'a').state, 'ready');
  const files = await manager.shell(`ls -l ${RT}/slot-a`);
  for (const name of ['boot.sh', 'native_service', 'nbt_reset']) assert.match(files, new RegExp(`-rwx.*${name}`));
  await assert.rejects(operate('install', { version: older }), /Restart the NBT and reconnect/);
});

test('a new version goes into the other slot', async () => {
  await start('a');
  assert.equal((await status()).running, 'a');
  // what another installer left for the next start goes, and BMW's process manager keeps its settings
  await manager.shell(`mkdir -p ${UPDATE}/slot && echo "install a" > ${UPDATE}/request`);
  const state = await operate('install', { version: newer });
  assert.deepEqual([state.running, state.selected, slotOf(state, 'b').state], ['a', 'b', 'ready']);
  assert.equal(await manager.shell(`ls -d ${UPDATE} /var/opt/sys/srm.cfg /var/opt/sys/libnbt_aa_guard.so 2>/dev/null; true`), '');
  await assert.rejects(operate('install', { version: newer, slot: 'a' }), /running phone slot/);
  assert.equal((await operate('select-slot', { slot: 'a' })).selected, 'a');
  await start('b');
  assert.equal((await operate('select-slot', { slot: 'b' })).selected, 'b');
  assert.equal((await status()).running, 'b');
});

test('the other slot can be removed and filled again', async () => {
  await assert.rejects(operate('remove-slot', { slot: 'b' }), /running/);
  assert.equal(slotOf(await operate('remove-slot', { slot: 'a' }), 'a').state, 'empty');
  assert.equal(slotOf(await operate('install', { version: older }), 'a').state, 'ready');
  manager.lines.length = 0;
  await operate('install', { version: older });
  assert.ok(manager.lines.some(line => /^ {2}same /.test(line)), 'unchanged files are written again');
});

test('records of the service: guard, failed start and leftovers', async () => {
  await manager.shell(`echo "1 3" > ${RT}/boot.guard; echo blocked > /fs/ram3/nbt-aa-guard; ` +
    `echo "- 0 1 0" > ${RT}/slot-a/state; echo x > ${RT}/slot-a/leftover; echo x > ${RT}/VERSION`);
  const state = await status();
  assert.equal(slotOf(state, 'a').starts, false);
  assert.equal(slotOf(await operate('install', { version: older }), 'a').starts, true);
  assert.equal(await manager.shell(`ls ${RT}/slot-a/leftover ${RT}/boot.guard ${RT}/VERSION 2>/dev/null; true`), '');
});

test('logs', async () => {
  await manager.shell(`mkdir -p ${RT}/logs ${RT}/snapshots && echo line > ${RT}/logs/one.log && ` +
    `echo "1.0 service start" > ${RT}/sessions.log && echo "0.5 service start" > ${RT}/sessions.log.1`);
  const { folder } = await operate('logs');
  const [archive] = fs.readdirSync(folder);
  assert.ok(fs.statSync(join(folder, archive)).size > 500);
});

test('the restart command runs nbt_reset of the running slot, the selected slot or none', async () => {
  const ran = async () => (await manager.shell(`(${RESET_COMMAND}) 2>&1; echo "code $?"`)).trim();
  for (const slot of ['a', 'b']) {
    await manager.shell(`cat > ${RT}/slot-${slot}/nbt_reset`, `#!/bin/sh\necho "reset ${slot}"\n`);
  }
  assert.equal(await ran(), 'reset b\ncode 0');
  await manager.shell(`rm ${SLOT_LINK} && echo a > ${RT}/slot`);
  assert.equal(await ran(), 'reset a\ncode 0');
  await manager.call('restart');
});

test('a package put back by another installer keeps its files', async () => {
  await start('b');
  await manager.connect();
  const manifest = PLUGIN + '/NbtAndroidAuto.manifest';
  const text = await manager.shell(`cat ${manifest}`);
  await operate('uninstall');
  await manager.shell(`cat > ${manifest} && rm ${RT}/disabled`, text);
  const state = await status();
  assert.ok(state.installed && !state.restartRequired, JSON.stringify(state));
});

test('uninstall, restart, gone, and installed again', async () => {
  await start('b');
  await manager.connect();
  assert.equal((await operate('uninstall')).restartRequired, true);
  assert.equal((await status()).restartRequired, true);
  await manager.restart();
  const state = await status();
  assert.equal(state.installed, false, JSON.stringify(state));
  assert.equal(await manager.shell(`ls -d ${RT} ${PLUGIN} 2>/dev/null; true`), '');
  assert.equal((await operate('install', { version: newer })).installed, true);
});

test('an install cut short is finished by the next one', async () => {
  await start('a');
  await manager.connect();
  let writes = 0;
  manager.hooks.before = command => {
    if (command.startsWith('cat > ') && (writes += 1) === 6) manager.drop();
  };
  await assert.rejects(operate('install', { version: older }));
  delete manager.hooks.before;
  await manager.restart();
  await start('a');
  assert.notEqual(slotOf(await status(), 'b').state, 'ready');
  assert.equal(slotOf(await operate('install', { version: older }), 'b').state, 'ready');
});

test('packages that were there before the slots', async () => {
  await manager.shell(`rm -rf ${RT}/slot-a ${RT}/slot-b /fs/ram3/*; echo x > ${RT}/native_service; echo 2026.11.20 > ${RT}/VERSION`);
  const state = await status();
  assert.ok(state.flags.older, JSON.stringify(state));
  await manager.shell(`echo x > ${RT}/iap.sh`);
  await assert.rejects(operate('install', { version: newer }), /2026\.11\.28 or older/);
  await manager.shell(`rm ${RT}/iap.sh; mkdir -p ${HMI}/Plugins/NbtAad`);
  await assert.rejects(operate('install', { version: newer }), /Remove NbtAad/);
  await manager.shell(`rm -r ${HMI}/Plugins/NbtAad`);
  assert.equal((await operate('install', { version: newer })).installed, true);
  assert.equal(await manager.shell(`ls ${RT}/native_service ${RT}/VERSION 2>/dev/null; true`), '');
});
