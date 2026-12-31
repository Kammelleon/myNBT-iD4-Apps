// SPDX-License-Identifier: GPL-3.0-only
// takes one cipher out of ssh2: it loads as WebAssembly at start, which a Node without a JIT compiler does not have
const CIPHER = 'chacha20-poly1305@openssh.com';
const LISTED = 'return (name) => ciphers.includes(CIPHER_INFO[name].sslName);';
const STAND_IN = `module.exports = async () => ({
  _malloc: () => 0, cwrap: () => () => { throw new Error('no poly1305'); },
});
`;

function unlisted(source) {
  if (source.split(LISTED).length !== 2) throw new Error('ssh2 lists its ciphers in another way.');
  return source.replace(LISTED, LISTED.replace('ciphers', `name !== '${CIPHER}' && ciphers`));
}

const patched = new Map([
  ['lib/protocol/crypto/poly1305.js', () => STAND_IN],
  ['lib/protocol/constants.js', unlisted],
]);

module.exports = { CIPHER, patched };
