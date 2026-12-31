// SPDX-License-Identifier: GPL-3.0-only
// an app made for Android 17 may not reach the car without a permission that this app does not ask for
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');

const read = file => readFileSync(join(__dirname, '../native/android', file), 'utf8');

test('the Android app is built for Android 16', () => {
  assert.match(read('variables.gradle'), /^\s*targetSdkVersion = 36$/m);
  assert.match(read('app/build.gradle'), /^\s*targetSdkVersion rootProject\.ext\.targetSdkVersion$/m);
});
