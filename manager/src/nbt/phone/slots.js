// SPDX-License-Identifier: GPL-3.0-only
// what each of the two phone package slots holds, and which one is in use now
const { RT, SLOT_LOADED } = require('./paths');
const { ascii, strip, slotComplete } = require('./status');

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

module.exports = { readSlots };
