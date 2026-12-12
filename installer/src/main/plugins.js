// SPDX-License-Identifier: GPL-3.0-only
const { existsSync, readdirSync } = require('node:fs');
const { join } = require('node:path');
const { pathToFileURL } = require('node:url');

function discoverPlugins(root) {
  const folder = join(root, 'plugins');
  return new Map(readdirSync(folder, { withFileTypes: true })
    .filter(entry => entry.isDirectory() && /^[a-z0-9-]+$/.test(entry.name))
    .flatMap(({ name: id }) => {
      const file = join(folder, id, 'installer/descriptor.js');
      if (!existsSync(file)) return [];
      const plugin = require(file);
      return [[id, { ...plugin, id, image: pathToFileURL(join(root, plugin.image)).href }]];
    }));
}

module.exports = { discoverPlugins };
