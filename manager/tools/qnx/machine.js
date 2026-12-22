// SPDX-License-Identifier: GPL-3.0-only
// start the QNX image in QEMU and connect to it with the Manager's own SSH transport
const { spawn } = require('node:child_process');
const { createServer } = require('node:net');
const { join } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { connect } = require('#nbt/ssh');
const { buildImage } = require('./image');

const QEMU = process.env.NBT_QEMU ?? 'qemu-system-i386';

function freePort() {
  return new Promise(resolve => {
    const server = createServer().listen(0, '127.0.0.1', () => {
      const { port } = server.address();
      server.close(() => resolve(port));
    });
  });
}

async function startMachine(folder) {
  const { image, fingerprint } = buildImage(folder);
  const port = await freePort();
  const qemu = spawn(QEMU, ['-machine', 'pc', '-cpu', 'n270', '-m', '768M', '-kernel', image, '-display', 'none', '-no-reboot',
    '-serial', 'file:' + join(folder, 'serial.log'), '-monitor', 'none', '-netdev',
    `user,id=net,hostfwd=tcp:127.0.0.1:${port}-:22`, '-device', 'e1000,netdev=net,romfile='], { stdio: ['ignore', 'inherit', 'inherit'] });
  let ended;
  qemu.once('error', error => { ended = error; });
  qemu.once('exit', code => { ended ??= new Error('QEMU ended with ' + code); });
  let problem;
  for (let attempt = 0; attempt < 60 && !ended; attempt += 1) {
    try {
      const session = await connect({ host: '127.0.0.1', port, password: '',
        verifyHostKey: key => key.fingerprint === fingerprint }, () => {});
      return { port, fingerprint, session, stop: () => { session.close(); qemu.kill(); } };
    } catch (error) {
      problem = error;
      await delay(1000);
    }
  }
  qemu.kill();
  throw ended ?? problem;
}

module.exports = { startMachine };
