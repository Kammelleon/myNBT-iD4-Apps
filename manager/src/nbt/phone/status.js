// SPDX-License-Identifier: GPL-3.0-only
// read the selected and running phone package slots
const { RT, PLUGIN, SLOT_FILE, SLOT_INFO, quote } = require('./paths');

const ascii = data => data.toString('latin1').replace(/[^\x00-\x7f]/g, '\uFFFD');

async function slotState(nbt) {
  const info = await nbt.read('cat ' + quote(SLOT_INFO));
  let running = null;
  for (const line of ascii(info.stdout).split(/\r\n|[\n\r\v\f\x1c-\x1e]/)) {
    if (line === 'running=a' || line === 'running=b') running = line[8];
  }
  const slot = await nbt.read('cat ' + quote(SLOT_FILE));
  const selected = ascii(slot.stdout).trim().toLowerCase().startsWith('b') ? 'b' : 'a';
  return { running, selected };
}

function packageStatus(installed, running, selected, version) {
  return { installed, running, selected, version, flags: { armed: installed } };
}

async function status(nbt, log = console.log) {
  const loader = quote(PLUGIN + '/libNbtAndroidAuto.so');
  const manifest = quote(PLUGIN + '/NbtAndroidAuto.manifest');
  const command = `test -d ${quote(PLUGIN)} && test -f ${loader} && test -f ${manifest} && test -d ${quote(RT)}`;
  const installed = (await nbt.read(command)).code === 0;
  const { running, selected } = await slotState(nbt);
  const { code, stdout } = await nbt.read(`cat '${RT}/slot-${selected}/version'`);
  const version = code === 0 ? ascii(stdout).trim() || null : null;
  log(`Phone package: ${installed ? 'installed' : 'not installed'}, selected slot ${selected.toUpperCase()}` +
    `, running slot ${running?.toUpperCase() ?? 'none'}${version ? ', version ' + version : ''}.`);
  return packageStatus(installed, running, selected, version);
}

module.exports = { ascii, slotState, packageStatus, status };
