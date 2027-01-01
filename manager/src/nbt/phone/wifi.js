// SPDX-License-Identifier: GPL-3.0-only
// the car's own Wi-Fi for wireless CarPlay and Android Auto: its name and password, and its port for the web page and SSH
const { InstallError } = require('../errors');
const { RT } = require('./paths');

// written by the phone project's nbt_wifi: the first while the Wi-Fi is on, the second one stays
const RUNNING = '/fs/ram3/nbt-wifi-ap';
const KEPT = RT + '/wifi.ap';
const SSH_CHOICE = RT + '/ssh-server';
const ADDRESS = '192.168.105.1';
const PORT = 8000;
const NOTHING = Buffer.alloc(0);

const ask = (session, command) => session.execute(command, { stdin: NOTHING, timeout: 30, check: false, maxOutput: 4096 });

function parse(text) {
  const value = key => text.match(new RegExp(`^${key} (.+)$`, 'm'))?.[1];
  const [name, password] = [value('ssid'), value('passphrase')];
  return name && password ? { name, password } : null;
}

async function network(session, path) {
  const { code, stdout } = await ask(session, `cat '${path}'`);
  return code === 0 ? parse(stdout.toString('utf8')) : null;
}

async function sshTicked(session) {
  const { code } = await ask(session, `test -e '${SSH_CHOICE}'`);
  if (code !== 0 && code !== 1) throw new InstallError('Cannot check ' + SSH_CHOICE);
  return code === 0;
}

// null while the head unit never had a Wi-Fi of its own
async function readWifi(session) {
  const on = await network(session, RUNNING);
  const found = on ?? await network(session, KEPT);
  return found && { ...found, on: on !== null, ssh: await sshTicked(session), address: ADDRESS, port: PORT };
}

module.exports = { readWifi, RUNNING, KEPT, SSH_CHOICE };
