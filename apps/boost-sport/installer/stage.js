// SPDX-License-Identifier: GPL-3.0-only
// prepare the Performance files and the local symbol map for Apps Manager
const { stageBuild, stageSport } = require('#nbt/sport-status');
const { loadPayload } = require('./payload');
const paths = require('./paths');

const stage = (source, target) => stageSport(paths, loadPayload, source, target);

if (require.main === module) stageBuild('boost-sport', paths, loadPayload);

module.exports = { stage };
