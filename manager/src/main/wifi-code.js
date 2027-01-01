// SPDX-License-Identifier: GPL-3.0-only
// the QR code that a phone's camera reads to join a Wi-Fi
const qrcode = require('qrcode-generator');

const escaped = text => text.replace(/[\\;,:"]/g, '\\$&');
const joinText = ({ name, password }) => `WIFI:T:WPA;S:${escaped(name)};P:${escaped(password)};;`;

// one string per row, 1 for a dark square; the light margin around the code is the window's
function wifiCode(network) {
  const code = qrcode(0, 'M');
  // the library takes one character per byte
  code.addData(Buffer.from(joinText(network), 'utf8').toString('latin1'), 'Byte');
  code.make();
  const all = [...Array(code.getModuleCount()).keys()];
  return all.map(row => all.map(column => Number(code.isDark(row, column))).join(''));
}

module.exports = { wifiCode, joinText };
