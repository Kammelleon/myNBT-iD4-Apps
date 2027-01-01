// SPDX-License-Identifier: GPL-3.0-only
// fixed answers of the head unit programs that the Manager starts, which Linux cannot run
const { RESET_COMMAND } = require('#nbt/restart');

const UNITS = ['0F13F0', '0F14B0', '0F1480', '0F1060', null];
const RESET_PROGRAM = /LD_LIBRARY_PATH=\S+ \$S\/nbt_reset$/;
const STARTED = 99;
const answer = (code, text = '') => ({ code, stdout: Buffer.from(text), stderr: Buffer.alloc(0) });

// "S3 <refused> <time> <raw> ..." with one pair per channel
function record(channels, channel, value) {
  const pairs = Array.from({ length: channels }, (_, index) =>
    index === channel && value !== null ? `1 ${value}` : '0 0');
  return `S3 0 ${pairs.join(' ')}\n`;
}

async function programAnswer(command, plain, onReset) {
  if (command === RESET_COMMAND) {
    const { code } = await plain(command.replace(RESET_PROGRAM, 'exit ' + STARTED));
    if (code !== STARTED) return answer(code);
    onReset();
    return answer(0);
  }
  const once = /ecu-identify --once (\d+)$/.exec(command);
  if (once) {
    const channel = Math.log2(Number(once[1]));
    return UNITS[channel] ? answer(0, record(UNITS.length, channel, Number.parseInt(UNITS[channel], 16))) : answer(8);
  }
  return null;
}

module.exports = { programAnswer, record };
