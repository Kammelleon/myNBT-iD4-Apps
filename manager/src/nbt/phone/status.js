// SPDX-License-Identifier: GPL-3.0-only
// read the selected and running phone package slots
const { RT, PLUGIN, SLOT_FILE, SLOT_INFO, GUARD_RAM, LOCK, MARK, REQUIRED, quote } = require('./paths');

const ascii = data => data.toString('latin1').replace(/[^\x00-\x7f]/g, '\uFFFD');
// the characters Python's str.strip() and str.split() treat as whitespace
const SPACE = '\\s\\x1c-\\x1f\\x85';
const strip = text => text.replace(new RegExp(`^[${SPACE}]+|[${SPACE}]+$`, 'g'), '');
const split = text => strip(text).split(new RegExp(`[${SPACE}]+`)).filter(Boolean);

async function slotState(nbt) {
  const info = await nbt.read('cat ' + quote(SLOT_INFO));
  let boot;
  let running = null;
  let disabled = false;
  let idle = false;
  for (const line of (info.code === 0 ? ascii(info.stdout) : '').split(/\r\n|[\n\r\v\f\x1c-\x1e]/)) {
    if (/^selected=[ab]$/.test(line)) boot = line[9];
    if (line === 'running=a' || line === 'running=b') running = line[8];
    if (line === 'running=disabled') disabled = true;
    if (line === 'running=none') idle = true;
  }
  const slot = await nbt.read('cat ' + quote(SLOT_FILE));
  const selected = strip(ascii(slot.stdout)).toLowerCase().startsWith('b') ? 'b' : 'a';
  return { running, selected, disabled, idle, boot };
}

// a slot still locked by an install, or one without every file both apps need, cannot serve them
async function slotComplete(nbt, slot) {
  const { code } = await nbt.read([...REQUIRED.map(name => `test -f '${slot}/${name}'`),
    `test ! -e '${slot}/${LOCK}'`].join(' && '));
  return code === 0;
}

// the loader passes over a slot whose last start was never confirmed; some versions also keep a record of their starts
async function slotStarts(nbt, folder) {
  if ((await nbt.read(`test ! -e '${folder}/${MARK}'`)).code !== 0) return false;
  if ((await nbt.read(`test ! -e '${folder}/state'`)).code === 0) return true;
  const { code, stdout } = await nbt.read(`cat '${folder}/state'`);
  const record = code === 0 && /^(?:-|\d+-\d+) ([01]) ([0-2]) [01]\n$/.exec(ascii(stdout));
  if (!record) return false;
  return record[1] === '1' || record[2] === '0' || (await nbt.read(`test -e '${folder}/proven'`)).code === 0;
}

// the disabled mark, or the restart guard after two starts in a row without the service. The guard's record stays
// behind when a version without a guard is installed over one that had it
async function turnedOff(nbt, slot) {
  if ((await nbt.read(`test -e '${RT}/disabled'`)).code === 0) return true;
  const { code, stdout } = await nbt.read(`cat '${RT}/boot.guard'`);
  const skipped = code === 0 ? split(ascii(stdout))[1] : undefined;
  return /^\d+$/.test(skipped ?? '') && Number(skipped) >= 2 &&
    (await nbt.read(`grep -q 'boot.guard' '${slot}/boot.sh'`)).code === 0;
}

async function guardBlocked(nbt) {
  const { code, stdout } = await nbt.read(`cat '${GUARD_RAM}'`);
  return code === 0 && strip(ascii(stdout)) === 'blocked';
}

function packageStatus(installed, running, selected, version, { complete = installed, disabled = false, idle = false } = {}) {
  return { installed, running, selected, version, flags: { armed: complete, disabled, idle } };
}

async function status(nbt, log = console.log) {
  const loader = quote(PLUGIN + '/libNbtAndroidAuto.so');
  const manifest = quote(PLUGIN + '/NbtAndroidAuto.manifest');
  const command = `test -d ${quote(PLUGIN)} && test -f ${loader} && test -f ${manifest} && test -d ${quote(RT)}`;
  const pair = (await nbt.read(command)).code === 0;
  // an install or uninstall that stopped half way leaves one of the folders
  const installed = pair || (await nbt.read(`test -e ${quote(PLUGIN)} -o -e ${quote(RT)}`)).code === 0;
  const { running, selected, boot, disabled: loaderOff, idle: loaderIdle } = await slotState(nbt);
  const { code, stdout } = await nbt.read(`cat '${RT}/slot-${selected}/version'`);
  let version = code === 0 ? strip(ascii(stdout)) || null : null;
  const complete = pair && await slotComplete(nbt, `${RT}/slot-${selected}`);
  // JayJay's and other packages without slots keep the programs in the runtime folder itself; an install moves
  // them into a slot
  const older = pair && !complete && !running && (await nbt.read(
    `test ! -e '${RT}/slot-a' && test ! -e '${RT}/slot-b' && test -f '${RT}/native_service'`)).code === 0;
  if (older) {
    const old = await nbt.read(`cat '${RT}/VERSION'`);
    version = old.code === 0 ? strip(ascii(old.stdout)) || null : null;
  }
  const disabled = complete && await turnedOff(nbt, `${RT}/slot-${selected}`);
  // the loader was off in this start or found no slot it may start, or boot.sh's guard keeps the service off in this start
  const idle = complete && !disabled && (loaderIdle || loaderOff || await guardBlocked(nbt));
  // a slot that was installed again or repaired since gets its next chance
  const rejected = complete && !disabled && (loaderIdle && (!boot || boot === selected) ||
    boot === selected && running && running !== selected) && !await slotStarts(nbt, `${RT}/slot-${selected}`);
  const state = rejected ? 'repair required' : !installed ? 'not installed' : disabled ? 'turned off' :
    older ? 'an older package without slots' : !complete ? 'incomplete' : idle ? 'not started in this start of the head unit' : 'installed';
  log(`Phone package: ${state}, selected slot ${selected.toUpperCase()}` +
    `, running slot ${running?.toUpperCase() ?? 'none'}${version ? ', version ' + version : ''}.`);
  const result = packageStatus(installed, running, selected, version, { complete, disabled, idle });
  if (rejected) result.flags.rejected = true;
  if (older) result.flags.older = true;
  return result;
}

module.exports = { ascii, strip, split, slotState, slotComplete, slotStarts, packageStatus, status };
