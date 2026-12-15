// SPDX-License-Identifier: GPL-3.0-only
// what each of the two phone package slots holds, which one is in use now, and changing the others
const { InstallError } = require('#nbt/errors');
const { RT, SLOT_FILE, SLOT_LOADED, RECORDS, MAIN } = require('./paths');
const { ascii, strip, slotState, slotComplete, status } = require('./status');

async function slotContent(nbt, slot, inUse) {
  const folder = `${RT}/slot-${slot}`;
  if ((await nbt.read(`test -d '${folder}'`)).code !== 0) return { slot, inUse, state: 'empty', version: null };
  const { code, stdout } = await nbt.read(`cat '${folder}/version'`);
  const version = code === 0 ? strip(ascii(stdout)) || null : null;
  return { slot, inUse, state: await slotComplete(nbt, folder) ? 'ready' : 'incomplete', version };
}

// the loader's own record counts too: an install refuses the slot it names
async function readSlots(nbt, running) {
  const { code, stdout } = await nbt.read(`cat '${SLOT_LOADED}'`);
  const loaded = code === 0 ? /^([ab])(?:\s|$)/.exec(ascii(stdout))?.[1] : undefined;
  const slots = [];
  for (const slot of ['a', 'b']) slots.push(await slotContent(nbt, slot, slot === running || slot === loaded));
  return slots;
}

async function runningSlot(nbt, state, existing) {
  const record = await nbt.read(`cat '${SLOT_LOADED}'`);
  if (record.code === 0) {
    const loaded = /^([ab])(?:\s+\d+-\d+)?$/.exec(ascii(record.stdout).trim())?.[1];
    if (loaded && (!state.running || loaded === state.running)) return loaded;
  } else if ((await nbt.read(`test ! -e '${SLOT_LOADED}'`)).code === 0) {
    if (state.running || state.idle || state.disabled || !existing) return state.running;
    // an older package without slots, or a first install that stopped before any slot: no slot can be running
    const slots = `test -d '${RT}/slot-a' -o -d '${RT}/slot-b'`;
    if ((await nbt.read(slots)).code === 1) return null;
  }
  throw new InstallError('Cannot identify the running phone slot. Restart the NBT and reconnect.');
}

// as About on the head unit selects a slot: its record of failed starts goes, or the loader would pass it over; the
// running slot keeps its record, the plugin is still writing it
async function select(nbt, slot, running) {
  await nbt.put(Buffer.from(slot + '\n'), SLOT_FILE, '644');
  if (slot !== running) await nbt.run('rm -f ' + RECORDS.map(name => `'${RT}/slot-${slot}/${name}'`).join(' '));
}

async function selectSlot(nbt, slot, log = console.log) {
  if (slot !== 'a' && slot !== 'b') throw new InstallError('Invalid slot: ' + slot);
  const running = await runningSlot(nbt, await slotState(nbt), true);
  if (!await slotComplete(nbt, `${RT}/slot-${slot}`)) throw new InstallError('That slot has no complete version.');
  await select(nbt, slot, running);
  log(`Slot ${slot.toUpperCase()} is used from the next start on.`);
  return status(nbt, log);
}

// the other slot has to be able to take over: it stays the only one
async function removeSlot(nbt, slot, log = console.log) {
  if (slot !== 'a' && slot !== 'b') throw new InstallError('Invalid slot: ' + slot);
  const other = slot === 'a' ? 'b' : 'a';
  const folder = `${RT}/slot-${slot}`;
  const state = await slotState(nbt);
  const running = await runningSlot(nbt, state, true);
  if (running === slot) throw new InstallError('Cannot remove the running phone slot.');
  if (!await slotComplete(nbt, `${RT}/slot-${other}`)) {
    throw new InstallError('The other slot has no complete version. Use Uninstall to remove the whole app.');
  }
  if (state.selected === slot) await select(nbt, other, running);
  // the loader starts any slot that has the main library, so it goes first
  await nbt.run(`rm -f '${folder}/${MAIN}'`);
  await nbt.run(`rm -rf '${folder}' && test ! -e '${folder}'`);
  log(`Slot ${slot.toUpperCase()} is empty. Slot ${other.toUpperCase()} is used from the next start on.`);
  return status(nbt, log);
}

module.exports = { readSlots, runningSlot, selectSlot, removeSlot };
