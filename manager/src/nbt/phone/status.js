// SPDX-License-Identifier: GPL-3.0-only
// read the selected and running phone package slots
const { RT, PLUGIN, SLOT_FILE, SLOT_INFO, GUARD_RAM, LOCK, REQUIRED, quote } = require('./paths');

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

// the disabled mark, or boot.sh's restart guard after two starts in a row without the service
async function turnedOff(nbt) {
  if ((await nbt.read(`test -e '${RT}/disabled'`)).code === 0) return true;
  const { code, stdout } = await nbt.read(`cat '${RT}/boot.guard'`);
  const skipped = code === 0 ? split(ascii(stdout))[1] : undefined;
  return /^\d+$/.test(skipped ?? '') && Number(skipped) >= 2;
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
  const version = code === 0 ? strip(ascii(stdout)) || null : null;
  const complete = pair && await slotComplete(nbt, `${RT}/slot-${selected}`);
  const disabled = complete && (loaderOff || await turnedOff(nbt));
  // the loader found no slot it may start, or boot.sh's guard keeps the service off in this start
  const idle = complete && !disabled && (loaderIdle || await guardBlocked(nbt));
  const rejected = complete && !disabled && (loaderIdle && (!boot || boot === selected) ||
    boot === selected && running && running !== selected);
  const state = rejected ? 'repair required' : !installed ? 'not installed' : disabled ? 'turned off' :
    !complete ? 'incomplete' : idle ? 'not started in this start of the head unit' : 'installed';
  log(`Phone package: ${state}, selected slot ${selected.toUpperCase()}` +
    `, running slot ${running?.toUpperCase() ?? 'none'}${version ? ', version ' + version : ''}.`);
  const result = packageStatus(installed, running, selected, version, { complete, disabled, idle });
  if (rejected) result.flags.rejected = true;
  return result;
}

module.exports = { ascii, strip, split, slotState, slotComplete, packageStatus, status };
