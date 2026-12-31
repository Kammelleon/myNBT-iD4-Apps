// SPDX-License-Identifier: GPL-3.0-only
// keeps the network adapters that the phone's system lists: Android does not let Node read them
const os = require('node:os');

function suppliedAdapters({ ask, interfaces = os.networkInterfaces }) {
  let latest = {};

  async function refresh() {
    try {
      interfaces();
    } catch {
      latest = await ask().catch(() => ({}));
    }
  }
  return { list: () => latest, refresh };
}

module.exports = { suppliedAdapters };
