// SPDX-License-Identifier: GPL-3.0-only
// read the selected and running phone package slots
const { RT, PLUGIN, SLOT_FILE, SLOT_INFO, quote } = require('./paths');

const ascii = data => data.toString('latin1').replace(/[^\x00-\x7f]/g, '\uFFFD');
// the characters Python's str.strip() and str.split() treat as whitespace
const SPACE = '\\s\\x1c-\\x1f\\x85';
const strip = text => text.replace(new RegExp(`^[${SPACE}]+|[${SPACE}]+$`, 'g'), '');
const split = text => strip(text).split(new RegExp(`[${SPACE}]+`)).filter(Boolean);

async function slotState(nbt) {
  const info = await nbt.read('cat ' + quote(SLOT_INFO));
  let running = null;
  let disabled = false;
  for (const line of ascii(info.stdout).split(/\r\n|[\n\r\v\f\x1c-\x1e]/)) {
    if (line === 'running=a' || line === 'running=b') running = line[8];
    if (line === 'running=disabled') disabled = true;
  }
  const slot = await nbt.read('cat ' + quote(SLOT_FILE));
  const selected = strip(ascii(slot.stdout)).toLowerCase().startsWith('b') ? 'b' : 'a';
  return { running, selected, disabled };
}

function packageStatus(installed, running, selected, version, { complete = installed, disabled = false } = {}) {
  return { installed, running, selected, version, flags: { armed: complete, disabled } };
}

async function status(nbt, log = console.log) {
  const loader = quote(PLUGIN + '/libNbtAndroidAuto.so');
  const manifest = quote(PLUGIN + '/NbtAndroidAuto.manifest');
  const command = `test -d ${quote(PLUGIN)} && test -f ${loader} && test -f ${manifest} && test -d ${quote(RT)}`;
  const complete = (await nbt.read(command)).code === 0;
  // an install or uninstall that stopped half way leaves one of the folders
  const installed = complete || (await nbt.read(`test -e ${quote(PLUGIN)} -o -e ${quote(RT)}`)).code === 0;
  const { running, selected, disabled: loaderOff } = await slotState(nbt);
  const { code, stdout } = await nbt.read(`cat '${RT}/slot-${selected}/version'`);
  const version = code === 0 ? strip(ascii(stdout)) || null : null;
  const disabled = installed && (loaderOff || (await nbt.read(`test -e '${RT}/disabled'`)).code === 0);
  const state = !installed ? 'not installed' : disabled ? 'turned off' : complete ? 'installed' : 'incomplete';
  log(`Phone package: ${state}, selected slot ${selected.toUpperCase()}` +
    `, running slot ${running?.toUpperCase() ?? 'none'}${version ? ', version ' + version : ''}.`);
  return packageStatus(installed, running, selected, version, { complete, disabled });
}

module.exports = { ascii, strip, split, slotState, packageStatus, status };
