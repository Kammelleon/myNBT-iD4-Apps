// SPDX-License-Identifier: GPL-3.0-only
// a description without the expected models or a different image set cannot drive the two dials
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { boostPayload } = require('./payload');
const { zip } = require('#tools/fake-sport');
const app = require('../descriptor');

test('refuse incompatible dial files before installation', async t => {
  const root = await fs.mkdtemp(join(tmpdir(), 'boost-dials-'));
  t.after(() => fs.rm(root, { force: true, recursive: true }));
  await boostPayload(root, 'gauges');
  const { providers, files } = await app.loadPayload(root, true);
  const xml = 'BoostAndTorque.xml';
  const images = 'BoostAndTorque_ALL_Images.zip';
  const old = Buffer.from(files[xml].toString().replace('55004', '55000'));
  await assert.rejects(app.install(null, providers, { ...files, [xml]: old }), /not a Boost and Torque file/);
  const wrong = { ...files, [images]: zip({ '55000.png': '' }) };
  await assert.rejects(app.install(null, providers, wrong), /is damaged/);
  for (const style of ['basic', 'bars', 'classic']) {
    await boostPayload(root, style);
    const other = await app.loadPayload(root, true);
    assert.equal(other.style, style);
    const mixed = { ...files, [images]: other.files[images] };
    await assert.rejects(app.install(null, providers, mixed), /is damaged/);
    const swapped = { ...other.files, [images]: files[images] };
    await assert.rejects(app.install(null, providers, swapped), /is damaged/);
  }
  await fs.writeFile(join(root, xml), old);
  await assert.rejects(app.loadPayload(root, true), /not a Boost and Torque file/);
});
