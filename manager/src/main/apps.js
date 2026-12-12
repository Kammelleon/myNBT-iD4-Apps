// SPDX-License-Identifier: GPL-3.0-only
const { existsSync, readdirSync } = require('node:fs');
const { join } = require('node:path');
const { pathToFileURL } = require('node:url');

function discoverApps(root) {
  const folder = join(root, 'apps');
  return new Map(readdirSync(folder, { withFileTypes: true })
    .filter(entry => entry.isDirectory() && /^[a-z0-9-]+$/.test(entry.name))
    .flatMap(({ name: id }) => {
      const file = join(folder, id, 'installer/descriptor.js');
      if (!existsSync(file)) return [];
      const app = require(file);
      return [[id, { ...app, id, image: pathToFileURL(join(root, app.image)).href }]];
    }));
}

module.exports = { discoverApps };
