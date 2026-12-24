// SPDX-License-Identifier: GPL-3.0-only
// a current page has matching payload files and no obsolete files
const { posixCksum } = require('#nbt/cksum');

async function checkPageUpdate(nbt, files) {
  for (const name of nbt.paths.PAYLOAD) {
    const installed = await nbt.payloadChecksum(name);
    const data = files[name];
    if (!installed || installed.size !== data.length || installed.crc !== posixCksum(data)) return { current: false };
  }
  for (const name of nbt.paths.OBSOLETE) {
    if (await nbt.exists(nbt.paths.managedPath(name))) return { current: false };
  }
  return { current: true };
}

module.exports = { checkPageUpdate };
