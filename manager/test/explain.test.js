// SPDX-License-Identifier: GPL-3.0-only
// every error the installer can raise gets a plain title and advice in the window
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { explainError } = require('../src/renderer/explain.js');

test('known errors get a plain title', () => {
  const cases = {
    'Restart not confirmed. Reconnect.': 'Restart not confirmed',
    'Another Manager holds the lock. Wait.': 'Another Manager holds the lock',
    'Remove NbtAad before installing the phone package.': 'Phone installation blocked',
    'Only QNX 6.5 x86 is supported. Found QNX arm 6.5.': 'Phone installation blocked',
    'SSH login succeeded, but the system could not be verified as QNX 6.5 x86.': 'System check failed',
    'SSH login succeeded, but the HMI data directory is unavailable.': 'HMI folder unavailable',
    'Login failed: wrong user or password.': 'Wrong password',
    'No connection to 169.254.199.99:22 (connect ETIMEDOUT)': "Can't reach the head unit",
    'No ENET link: this PC has no 169.254 address, so the subnet was not searched.': 'No ENET connection',
    'No SSH server found': 'No SSH server found',
    'Could not read the network adapters.': 'Could not read the network adapters',
    'No ENET gateway (DIAGADR 10) answered. Cable connected and ignition on?': 'No head unit found',
    'No head unit over Wi-Fi or ENET.': 'No head unit found',
    'macOS may block the connection to 169.254.7.118:6801 (connect EHOSTUNREACH).': 'macOS may block the connection',
    'More than one ENET gateway answered (a, b). Connect only the intended vehicle.': 'More than one car answered',
    'The open sequence failed after it began, so SSH may now be open on x.': 'Opening SSH did not finish',
    'The unit accepted the open sequence but SSH was not confirmed on x; it may still be coming up.': 'SSH is not confirmed yet',
    'The close attempt could not be verified, so SSH may still be open on x.': 'SSH may still be open',
    'A previous close of this unit was never confirmed, so SSH may still be open; x': 'SSH may still be open',
    'SSH error: Connection lost.': 'Lost connection to the head unit',
    'SSH login not finished after 90 s (last step: connected).': 'The head unit is too slow',
    'Timeout: cat /x': 'No answer from the head unit',
    'Missing framework symbols: a, b': "This head unit isn't supported",
    'Invalid head unit framework library: bad': "Can't check the head unit",
    'Could not read framework library completely: /x': "Can't check the head unit",
    'Read-back mismatch: /x': "A file didn't copy correctly",
    'Invalid checksum for /x': "A file didn't copy correctly",
    'Unknown files left in /x/XDrive: car': 'Files left on the head unit',
    'Page directory is a symbolic link': 'Unexpected files on the head unit',
    'Invalid payload in /x: empty app file': 'Damaged download',
    'Package damaged: slot/boot.sh': 'Damaged package',
    'Download failed: GitHub answered 503': 'Download failed',
    'Unknown package format. This version needs a newer Apps Manager.': 'This version can\'t be installed',
    'Install BoostAndTorque before running the boost reader': 'Install the app first',
    'Boost and torque log unavailable': 'No log yet',
    'xDrive is off. Switch it on.': 'xDrive is off',
    'xDrive not read: the car gave no clear answer.': 'Can\'t tell whether xDrive is on',
    'Command failed (1): rm /x\nno such file': 'The head unit refused a command',
    'Another operation is in progress.': 'Still busy',
  };
  for (const [error, title] of Object.entries(cases)) assert.equal(explainError(error).title, title, error);
});

test('details that matter stay in the advice', () => {
  assert.match(explainError('No connection to 169.254.1.2:31 (x)').advice, /169\.254\.1\.2:31/);
  assert.match(explainError('Unknown files left in /x/XDrive: car').advice, /^car in \/x\/XDrive .*latest one/);
  assert.match(explainError('Missing framework symbols: core_export').advice, /core_export/);
  assert.match(explainError('macOS may block the connection to 169.254.1.2:6801 (x)').advice, /Local Network/);
});

test('unknown errors keep their first line', () => {
  assert.deepEqual(explainError('Strange thing\nmore'), { title: 'Something went wrong', advice: 'Strange thing' });
});
