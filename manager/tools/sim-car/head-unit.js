// SPDX-License-Identifier: GPL-3.0-only
// runs the Manager's commands in a folder that looks like the head unit's disk, inside the development container only
const { spawn } = require('node:child_process');
const { existsSync } = require('node:fs');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { SYSTEM, HMI_DIRECTORY } = require('#nbt/access');
const { HMI, RT, SLOT_INFO, SLOT_LINK, SLOT_LOADED } = require('#nbt/phone/paths');
const { programAnswer } = require('./programs');
const { seed } = require('./disk');

const RAM = '/fs/ram3';
const SYSTEM_TEXT = 'QNX\nx86pc\n6.5.0\n';
const FOLDERS = 'fs|opt|var|mnt|net|dev|proc|lib|usr';
const PATH = new RegExp(`(^|[\\s'"=(:>;])/(?!dev/null)(${FOLDERS})(?=[/\\s'":;)]|$)`, 'g');
const FOREIGN = new RegExp(`(?:^|[\\s'"=(:>;])/(?!dev/null|(?:${FOLDERS})(?:[/\\s'":;)]|$))`);
const inContainer = () => existsSync('/.dockerenv');
const result = (code, stdout = '', stderr = '') =>
  ({ code, stdout: Buffer.from(stdout, 'latin1'), stderr: Buffer.from(stderr, 'latin1') });

// outside the container only the login check is answered
async function answerCheck(command) {
  if (command === SYSTEM) return result(0, SYSTEM_TEXT);
  return command === HMI_DIRECTORY ? result(0) : result(127, '', 'not found\n');
}

function shell(root, command, stdin) {
  return new Promise((resolve, reject) => {
    const child = spawn('/bin/sh', ['-c', command], { cwd: root, env: { PATH: join(root, 'bin'), HOME: root } });
    const [out, err] = [[], []];
    child.stdout.on('data', chunk => out.push(chunk));
    child.stderr.on('data', chunk => err.push(chunk));
    child.stdin.on('error', () => {});
    child.once('error', reject);
    child.once('close', code => resolve({ code: code ?? 1, stdout: Buffer.concat(out), stderr: Buffer.concat(err) }));
    child.stdin.end(stdin);
  });
}

function createHeadUnit({ root, payload, onReset }) {
  if (!inContainer()) return { run: answerCheck, seed: async () => {}, restart: async () => {}, shell: answerCheck };
  const inside = text => text.replace(PATH, (_all, before, folder) => before + root + '/' + folder);
  const outside = data => !data.includes(root) ? data :
    Buffer.from(data.toString('latin1').replaceAll(root, ''), 'latin1');

  async function plain(command, stdin = Buffer.alloc(0)) {
    if (FOREIGN.test(command)) return result(127, '', 'not a path of the head unit\n');
    const { code, stdout, stderr } = await shell(root, inside(command), stdin);
    return { code, stdout: outside(stdout), stderr: outside(stderr) };
  }

  async function run(command, stdin) {
    return await programAnswer(command, plain, onReset) ?? plain(command, stdin);
  }

  // the package's loader starts the selected slot and leaves these marks
  async function restart() {
    await plain(`rm -rf ${RAM} && mkdir -p ${RAM}`);
    const { code, stdout } = await plain(`test ! -e ${RT}/disabled && cat ${RT}/slot`);
    const slot = stdout.toString().trim();
    if (code !== 0 || !/^[ab]$/.test(slot)) return;
    await plain(`rm -f ${RT}/slot-${slot}/unproven && ln -s ${RT}/slot-${slot} ${SLOT_LINK} && ` +
      `echo "selected=${slot}\nrunning=${slot}" > ${SLOT_INFO} && echo ${slot} > ${SLOT_LOADED}`);
  }
  return { run, restart, shell: plain, seed: () => seed({ root, payload, folders: [HMI, RAM] }) };
}

async function removeDisk(root) {
  await fs.rm(root, { recursive: true, force: true });
}

module.exports = { createHeadUnit, inContainer, removeDisk };
