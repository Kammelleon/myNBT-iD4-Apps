// SPDX-License-Identifier: GPL-3.0-only
// the price of a litre of fuel in cents, one number in the app's folder, which the page's own buttons also write
const { InstallError } = require('./errors');

const FILE = 'price';
const LOWEST = 50, HIGHEST = 300;
// amount: a field to type in instead of a list; its value is in hundredths
const FIELD = {
  key: FILE, label: 'Fuel price', value: '',
  amount: { lowest: LOWEST, highest: HIGHEST, unit: '€ per litre', example: '1.45' },
  tip: 'What a litre costs. Also on the NBT: + and − on the page.',
};

const known = text => /^[1-9]\d*$/.test(text) && +text >= LOWEST && +text <= HIGHEST;

// the window sends the fields as settings.dids: undefined keeps what the NBT has, null removes it
function prepare(settings = {}) {
  const chosen = (settings?.dids ?? settings)?.[FILE];
  if (chosen == null) return undefined;
  if (chosen === '') return null;
  if (!known(String(chosen))) throw new InstallError('The fuel price has to be from 0.50 to 3.00 € per litre.');
  return Buffer.from(chosen + '\n');
}

function parse(data) {
  const text = data?.toString('latin1').replace(/\n$/, '') ?? '';
  return known(text) ? text : '';
}

module.exports = { FILE, FIELD, prepare, parse };
