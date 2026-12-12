// SPDX-License-Identifier: GPL-3.0-only
// tokenize commands with the installer's POSIX shlex rules
const SPACE = ' \t\r\n';
const PUNCTUATION = '();<>|&';

function word(command, start) {
  let token = '';
  let quote = '';
  let index = start;
  for (; index < command.length; index += 1) {
    const char = command[index];
    if (!quote && (SPACE.includes(char) || PUNCTUATION.includes(char) || char === '#')) break;
    if (char === quote) {
      quote = '';
    } else if (!quote && (char === "'" || char === '"')) {
      quote = char;
    } else if (char === '\\' && quote !== "'") {
      const next = command[++index];
      if (next === undefined) throw new Error('No escaped character');
      if (quote && next !== quote && next !== '\\') token += '\\';
      token += next;
    } else {
      token += char;
    }
  }
  if (quote) throw new Error('No closing quotation');
  return [token, index];
}

function* shellWords(command) {
  let index = 0;
  while (index < command.length) {
    const char = command[index];
    if (SPACE.includes(char)) {
      index += 1;
    } else if (char === '#') {
      const end = command.indexOf('\n', index);
      index = end === -1 ? command.length : end + 1;
    } else if (PUNCTUATION.includes(char)) {
      const start = index++;
      while (index < command.length && PUNCTUATION.includes(command[index])) index += 1;
      yield command.slice(start, index);
    } else {
      let token;
      [token, index] = word(command, index);
      yield token;
    }
  }
}

module.exports = { shellWords };
