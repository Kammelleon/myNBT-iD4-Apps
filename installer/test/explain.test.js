// SPDX-License-Identifier: GPL-3.0-only
// every error the installer can raise gets a plain title and advice in the window
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { explainError } = require('../src/renderer/explain.js');

test('known errors get a plain title', () => {
  const cases = {
    'Login failed: wrong user or password.': 'Wrong password',
    'No connection to 169.254.199.99:22 (connect ETIMEDOUT)': 'Head unit not reachable',
    'No ENET link: this PC has no 169.254 address, so the subnet was not searched.': 'No ENET connection',
    'No head unit found': 'No head unit found',
    'SSH error: Connection lost.': 'Connection lost',
    'Timeout: cat /x': 'The head unit did not answer in time',
    'Missing framework symbols: a, b': 'This head unit is not supported',
    'Invalid head unit framework library: bad': 'Could not check the head unit',
    'Could not read framework library completely: /x': 'Could not check the head unit',
    'Read-back mismatch: /x': 'A file did not copy correctly',
    'Invalid checksum for /x': 'A file did not copy correctly',
    'Page directory is a symbolic link': 'Unexpected files on the head unit',
    'Invalid payload in /x: empty plugin file': 'This installer is damaged',
    'Install BoostAndTorque before running the boost reader': 'Install the page first',
    'Boost and torque log unavailable': 'No log yet',
    'Command failed (1): rm /x\nno such file': 'The head unit refused a command',
    'Another operation is in progress.': 'Please wait',
  };
  for (const [error, title] of Object.entries(cases)) assert.equal(explainError(error).title, title, error);
});

test('details that matter stay in the advice', () => {
  assert.match(explainError('No connection to 169.254.1.2:31 (x)').advice, /169\.254\.1\.2, port 31/);
  assert.match(explainError('Missing framework symbols: core_export').advice, /core_export/);
});

test('unknown errors keep their first line', () => {
  assert.deepEqual(explainError('Strange thing\nmore'), { title: 'Something went wrong', advice: 'Strange thing' });
});
