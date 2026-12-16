// SPDX-License-Identifier: GPL-3.0-only
// the Boost and torque operations the Manager's window does not offer, against real QNX commands
const assert = require('node:assert/strict');
const { after, before, test } = require('node:test');
const app = require('#boost/descriptor');
const { DIRECTORY, READER, managedPath } = require('#boost/paths');
const { openManager } = require('../tools/qnx/window');

let manager;

before(async () => { manager = await openManager('reader'); });
after(() => manager?.stop());

test('speed and the boost reader', async () => {
  await manager.connect();
  await manager.shell(`mkdir -p '${DIRECTORY}' && cat > '${managedPath(READER)}'`, '#!/bin/sh\necho "reader $*"\nexit 5\n');
  const remote = app.remote(manager.session());
  assert.equal(await app.setSpeed(remote, 'fast', () => {}), 3);
  assert.equal((await app.status(remote, () => {})).speed, 3);
  assert.equal(await app.runReader(remote, manager.logs, undefined, () => {}), 5);
  assert.equal(await app.runReader(remote, manager.logs, 60, () => {}), 5);
});
