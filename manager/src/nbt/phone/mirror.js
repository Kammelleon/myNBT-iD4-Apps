// SPDX-License-Identifier: GPL-3.0-only
// optional Raspberry Pi pairing in the staged phone slot
const { InstallError } = require('#nbt/errors');
const { RT } = require('./paths');
const { slotState } = require('./status');

async function withMirror(nbt, state) {
  if (!state.installed || !['a', 'b'].includes(state.selected)) return state;
  const { code } = await nbt.read(`test -s '${RT}/slot-${state.selected}/mirror.key'`);
  return { ...state, mirror: code === 0 };
}

function checkOption(option) {
  if (option === undefined || option === false || option === true) return;
  if (typeof option !== 'string' || !/^[0-9a-f]{32}$/i.test(option)) {
    throw new InstallError('Enter the 32-character board code from the Raspberry Pi installer.');
  }
}

async function stageMirror(nbt, option, selected, target, keep) {
  if (option === undefined) return undefined;
  checkOption(option);
  const from = `${RT}/slot-${selected}/mirror.key`;
  const into = `${RT}/slot-${target}/mirror.key`;
  if (option === false) {
    await nbt.run(`rm -f '${into}'`);
    return false;
  }
  if (option === true) {
    await nbt.run(`test -s '${from}'`);
    if (selected !== target) {
      await nbt.run(`rm -f '${into}' && cp '${from}' '${into}' && chmod 600 '${into}'`);
    }
  } else {
    await nbt.put(Buffer.from(option, 'hex'), into, '600');
  }
  keep.add('mirror.key');
  return true;
}

// Apply changes: only the board code in the slot the next start uses; the package, the startup guard and the
// slots' records stay as they are
async function applyMirror(nbt, option, log = console.log) {
  if (option === undefined || option === true) throw new InstallError('Nothing to change.');
  checkOption(option);
  const { selected } = await slotState(nbt);
  if (!['a', 'b'].includes(selected)) throw new InstallError('Install Android Auto and CarPlay first.');
  const into = `${RT}/slot-${selected}/mirror.key`;
  if (option === false) await nbt.run(`rm -f '${into}'`);
  else await nbt.put(Buffer.from(option, 'hex'), into, '600');
  log(`AirPlay Screen Cloning ${option === false ? 'removed from' : 'set up in'} slot ${selected.toUpperCase()}. ` +
    'It takes effect after iDrive restarts.');
  return option !== false;
}

module.exports = { withMirror, checkOption, stageMirror, applyMirror };
