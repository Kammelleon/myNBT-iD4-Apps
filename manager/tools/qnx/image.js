// SPDX-License-Identifier: GPL-3.0-only
// a QNX 6.5 x86 boot image with an SSH server and only those shell commands the head unit has
const { execFileSync } = require('node:child_process');
const { generateKeyPairSync } = require('node:crypto');
const fs = require('node:fs');
const { join } = require('node:path');
const { utils } = require('ssh2');
const { fingerprintOf } = require('#nbt/ssh');

const SDP = process.env.NBT_QNX650 ?? 'C:/QNX650';
const TARGET = SDP + '/target/qnx6';
const FOLDERS = ['bin', 'usr/bin', 'sbin', 'usr/sbin'];
// libcpp.so.4: the C++ runtime the project's readers link, which the head unit keeps in /lib
const LIBRARIES = ['libc.so', 'libm.so', 'libcpp.so.4', 'libz.so.2', 'libsocket.so', 'libcrypto.so.1', 'libcam.so', 'io-blk.so', 'cam-disk.so',
  'fs-qnx6.so', 'devnp-e1000.so'];
const SERVICES = ['devc-ser8250', 'devb-ram', 'mkqnx6fs', 'pci-bios', 'io-pkt-v4-hc', 'ifconfig', 'random', 'sshd', 'slogger', 'mount', 'pipe', 'devc-pty'];
const HEADER = 0x180;

const commands = () => fs.readFileSync(join(__dirname, 'commands.txt'), 'utf8').split(/\r?\n/)
  .filter(line => line && !line.startsWith('#')).flatMap(line => line.split(' '));

function program(name) {
  const folder = FOLDERS.find(folder => fs.existsSync(`${TARGET}/x86/${folder}/${name}`));
  if (!folder) throw new Error('Not in the QNX SDP: ' + name);
  return `${TARGET}/x86/${folder}/${name}`;
}

function buildFile(folder, hostKey) {
  const files = {
    '/etc/passwd': 'root::0:0:root:/:/bin/sh\nsshd:x:15:6:sshd:/:/bin/false\n',
    '/etc/group': 'root:x:0:root\nsshd:x:6:\n',
    '/etc/ssh/sshd_config': 'PermitRootLogin yes\nPermitEmptyPasswords yes\nUsePrivilegeSeparation no\n' +
      'HostKey /etc/ssh/key\nMaxStartups 100\n',
    '/etc/ssh/key': hostKey,
  };
  const lines = Object.entries(files).map(([path, text], index) => {
    const source = join(folder, 'file-' + index).replaceAll('\\', '/');
    fs.writeFileSync(source, text);
    return `[perms=${path.endsWith('key') ? '0600' : '0644'}] ${path}=${source}`;
  });
  const start = fs.readFileSync(join(__dirname, 'start.build'), 'utf8').replaceAll('\r', '');
  return [start, ...LIBRARIES, '[type=link] /usr/lib/ldqnx.so.2=/proc/boot/libc.so.3', '[type=link] /bin/sh=/bin/ksh',
    '[type=link] /proc/boot/sh=/bin/ksh', '[data=c]', ...SERVICES.map(name => `${name}=${program(name)}`),
    ...commands().map(name => `/bin/${name}=${program(name)}`), ...lines, ''].join('\n');
}

// mkifs writes an ELF file; an emulator loads it only with a Multiboot header within the first 8192 bytes
function multiboot(elf) {
  if (elf.readUInt32LE(28) !== 52 || elf.readUInt32LE(56) !== HEADER) throw new Error('Unexpected mkifs layout');
  const head = Buffer.alloc(HEADER);
  Buffer.from([0x7F, 0x45, 0x4C, 0x46, 1, 1, 1]).copy(head);
  [2, 3].forEach((value, index) => head.writeUInt16LE(value, 16 + 2 * index));
  [1, elf.readUInt32LE(24), 52, 0, 0].forEach((value, index) => head.writeUInt32LE(value, 20 + 4 * index));
  [52, 32, 1].forEach((value, index) => head.writeUInt16LE(value, 40 + 2 * index));
  elf.copy(head, 52, 52, 84);
  [0x1BADB002, 0, 0xE4524FFE].forEach((value, index) => head.writeUInt32LE(value, 0x60 + 4 * index));
  return Buffer.concat([head, elf.subarray(HEADER)]);
}

function buildImage(folder) {
  fs.mkdirSync(folder, { recursive: true });
  const [description, elf, image] = ['image.build', 'image.elf', 'image.bin'].map(name => join(folder, name));
  const { privateKey } = generateKeyPairSync('rsa', { modulusLength: 2048 });
  const hostKey = privateKey.export({ type: 'pkcs1', format: 'pem' });
  const fingerprint = fingerprintOf(utils.parseKey(hostKey).getPublicSSH());
  fs.writeFileSync(description, buildFile(folder, hostKey));
  execFileSync(SDP + '/host/win32/x86/usr/bin/mkifs.exe', [description, elf],
    { env: { ...process.env, QNX_HOST: SDP + '/host/win32/x86', QNX_TARGET: TARGET }, stdio: 'inherit' });
  fs.writeFileSync(image, multiboot(fs.readFileSync(elf)));
  return { image, fingerprint };
}

module.exports = { buildImage, commands };
