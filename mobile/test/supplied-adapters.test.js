// SPDX-License-Identifier: GPL-3.0-only
// the adapters that the phone's system lists when Node may not
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { suppliedAdapters } = require('../node/supplied-adapters');

const WIFI = { wlan0: [{ family: 'IPv4', address: '192.168.4.2', internal: false }] };
const refused = () => { throw new Error('Permission denied'); };

test('the system is asked again before each request, because the phone changes networks', async () => {
  const answers = [WIFI, {}];
  const adapters = suppliedAdapters({ ask: async () => answers.shift(), interfaces: refused });
  assert.deepEqual(adapters.list(), {});
  await adapters.refresh();
  assert.deepEqual(adapters.list(), WIFI);
  await adapters.refresh();
  assert.deepEqual(adapters.list(), {});
});

test('the system is not asked when Node can list them, and its failure stops no request', async () => {
  let asked = 0;
  const ask = async () => { asked += 1; throw new Error('no'); };
  await suppliedAdapters({ ask, interfaces: () => WIFI }).refresh();
  assert.equal(asked, 0);
  const adapters = suppliedAdapters({ ask, interfaces: refused });
  await adapters.refresh();
  assert.deepEqual([asked, adapters.list()], [1, {}]);
});
