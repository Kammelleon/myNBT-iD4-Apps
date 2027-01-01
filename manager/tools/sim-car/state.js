// SPDX-License-Identifier: GPL-3.0-only
// what the simulated car remembers: whether SSH is open, the challenge it sent, and its answers to diagnostics
const { randomBytes } = require('node:crypto');
const { calculateKey } = require('#nbt/enet/seed-key');

const VIN = 'WBAXX1234567890AB';
const SOFTWARE = '00000002000000' + '01000000010a0b0c' + '0600001275030d01';
const CHALLENGE = '3101fd2effffffff';
const KEY = '3101fd2f00000020';
const hex = text => Buffer.from(text, 'latin1').toString('hex');
const refuse = (uds, code) => '7f' + uds.slice(0, 2) + code;

function createState({ open, huIp, faults, onSsh, onReset }) {
  const state = { open, starts: 0 };
  let extended = false;
  let seed = null;
  let unlocked = false;
  const change = to => {
    state.open = to;
    onSsh(to);
  };
  const reads = new Map([
    ['22f101', '62f101' + SOFTWARE],
    ['22f190', '62f190' + hex(VIN)],
    ['22172a', '62172a00' + Buffer.from(huIp.split('.').map(Number)).toString('hex')],
  ]);
  const actions = {
    1003() { extended = true; return '5003003201f4'; },
    1101() {
      if (faults.get('reset-refused')) return refuse('11', '22');
      onReset();
      return '5101';
    },
    '3103a0b0': () => '7103a0b0' + (state.open ? '01' : '00'),
    '3101a0b0'() {
      if (!extended) return refuse('31', '7f');
      change(false);
      return '7101a0b0';
    },
    '3101fdac'() {
      if (!unlocked) return refuse('31', '33');
      unlocked = false;
      change(true);
      return '7101fdac';
    },
    [CHALLENGE]() {
      if (!extended) return refuse('31', '7f');
      seed = randomBytes(8);
      return '7101fd2e' + seed.toString('hex');
    },
  };

  state.answer = uds => {
    if (uds.startsWith(KEY)) {
      unlocked = seed !== null && uds.slice(KEY.length) === calculateKey(seed).toString('hex');
      seed = null;
      return unlocked ? '7101fd2f' : refuse(uds, '35');
    }
    return reads.get(uds) ?? actions[uds]?.() ?? refuse(uds, '11');
  };
  return state;
}

module.exports = { VIN, createState };
