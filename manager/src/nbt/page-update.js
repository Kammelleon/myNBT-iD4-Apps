// SPDX-License-Identifier: GPL-3.0-only
// a page is current when every payload file on the head unit matches the one in this build
const { posixCksum } = require('#nbt/cksum');

async function checkPageUpdate(nbt, files) {
  for (const name of nbt.paths.PAYLOAD) {
    const installed = await nbt.payloadChecksum(name);
    const data = files[name];
    if (!installed || installed.size !== data.length || installed.crc !== posixCksum(data)) return { current: false };
  }
  return { current: true };
}

module.exports = { checkPageUpdate };
