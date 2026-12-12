// SPDX-License-Identifier: GPL-3.0-only
const { pagePaths } = require('#nbt/page-paths');

module.exports = pagePaths('EngineTemperatures', '/fs/ram3/engine-temperatures-page.log', {
  images: false,
  programs: ['temperature_panel'],
});
