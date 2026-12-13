// SPDX-License-Identifier: GPL-3.0-only
// Apps Manager entry point for the Performance page
const { check } = require('#nbt/page-install');
const { sportRemote } = require('#nbt/sport-page');
const { sportStatus } = require('#nbt/sport-status');
const { loadPayload, validatePayload } = require('./payload');
const paths = require('./paths');

const SportRemote = sportRemote(paths, validatePayload);

module.exports = {
  fileCount: paths.PAYLOAD.length,
  remote: transport => new SportRemote(transport),
  loadPayload,
  install: (nbt, ...args) => nbt.install(...args),
  check,
  ...sportStatus(paths),
};
