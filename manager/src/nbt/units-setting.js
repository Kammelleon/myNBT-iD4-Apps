// SPDX-License-Identifier: GPL-3.0-only
// the units a Sport page shows: one word in the app's folder, which OPTION > Settings > Units on the NBT also writes
const { InstallError } = require('./errors');

const UNITS = 'units';
const MODES = ['automatic', 'metric', 'imperial'];
const FIELD = {
  key: UNITS, label: 'Units', value: 'automatic',
  options: [
    { value: 'automatic', label: 'Automatic (as in iDrive)' },
    { value: 'metric', label: 'Metric' },
    { value: 'imperial', label: 'Imperial' },
  ],
  tip: 'What the app shows: the units set in iDrive, or always metric or imperial. ' +
    'It can be changed later on the NBT under OPTION > Settings > Units.',
};
const NOTE = 'Units can be changed later on the NBT under OPTION > Settings > Units.';

// the window sends the fields as settings.dids; no choice keeps what the NBT has
function prepareUnits(settings = {}) {
  const chosen = (settings?.dids ?? settings)?.[UNITS];
  if (chosen == null) return null;
  if (!MODES.includes(String(chosen))) throw new InstallError('Unknown units: ' + chosen);
  return Buffer.from(chosen + '\n');
}

// the page reads a missing or unknown file as automatic
function parseUnits(text) {
  const word = text == null ? '' : text.toString('latin1').split('\n')[0];
  return MODES.includes(word) && /^[a-z]+\n?$/.test(text.toString('latin1')) ? word : 'automatic';
}

module.exports = { UNITS, FIELD, NOTE, prepareUnits, parseUnits };
