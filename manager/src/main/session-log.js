// SPDX-License-Identifier: GPL-3.0-only
// the Manager's own log: one file per start in mynbt/logs/installer next to the program, with every step and answer
// what it saves from the head unit goes to mynbt/logs/nbt
const fs = require('node:fs');
const os = require('node:os');
const { join } = require('node:path');
const { scrub } = require('#nbt/phone/privacy');

const two = value => String(value).padStart(2, '0');
const day = now => `${now.getFullYear()}-${two(now.getMonth() + 1)}-${two(now.getDate())}`;
const clock = now => [now.getHours(), now.getMinutes(), now.getSeconds()].map(two);
const stamp = now => day(now) + '_' + clock(now).join('-');
const MAX_TEXT = 2000;
const OWN = 'installer';

// the first folder that can be written; a program on a read-only drive keeps its logs with its settings
function create(folders, name) {
  for (const folder of folders) {
    try {
      fs.mkdirSync(join(folder, OWN), { recursive: true });
      for (let count = 1; ; count += 1) {
        const path = join(folder, OWN, name + (count > 1 ? '-' + count : '') + '.log');
        try {
          return { folder, path, file: fs.openSync(path, 'ax') };
        } catch (error) {
          if (error.code !== 'EEXIST') throw error;
        }
      }
    } catch { /* the next folder */ }
  }
  return { folder: folders.at(-1), path: null, file: null };
}

const short = text => text.length > MAX_TEXT ? text.slice(0, MAX_TEXT) + ` ... (${text.length} characters)` : text;

function sessionLog({ folders, now = () => new Date(), home = os.homedir() }) {
  let { folder, path, file } = create(folders, stamp(now()));

  function write(text) {
    if (file === null) return;
    const time = now();
    const start = clock(time).join(':') + '.' + String(time.getMilliseconds()).padStart(3, '0') + ' ';
    const plain = scrub(Buffer.from(short(String(text)).replaceAll(home, '~'), 'utf8')).data.toString('utf8');
    try {
      fs.writeSync(file, start + plain.trimEnd().replace(/\r?\n/g, '\n' + ' '.repeat(start.length)) + '\n');
    } catch {
      // a full or removed drive must not stop the Manager
      file = null;
    }
  }

  function failure(what, error) {
    write(`${what}: ${error?.stack ?? error}` + (error?.cause ? `\ncause: ${error.cause.stack ?? error.cause}` : ''));
  }

  // every command with its exit code, time and size; what a file contains is never written
  function watch(session) {
    return { ...session, async execute(command, options) {
      const started = Date.now();
      const took = () => Date.now() - started + ' ms';
      try {
        const result = await session.execute(command, options);
        const size = (options.stdin?.length ? options.stdin.length + ' B sent, ' : '') + result.stdout.length + ' B received';
        write(`$ ${command}\n-> ${result.code}, ${took()}, ${size}` +
          (result.stderr.length ? '\n' + result.stderr.toString('utf8') : ''));
        return result;
      } catch (error) {
        write(`$ ${command}\n-> failed after ${took()}: ${error.message}`);
        throw error;
      }
    } };
  }

  return { folder, path, write, failure, watch };
}

const silent = { folder: null, path: null, write() {}, failure() {}, watch: session => session };

module.exports = { sessionLog, silent, stamp };
