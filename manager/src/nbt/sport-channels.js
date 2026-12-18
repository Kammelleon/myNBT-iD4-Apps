// SPDX-License-Identifier: GPL-3.0-only
// the channels file of a Sport app, written from the DID profile of the chosen control unit tables
const { InstallError } = require('./errors');
const { PROFILES } = require('./profiles');
const VALUES = require('../../../platform/ecu-profiles/values.json').values;
const NAMES = require('../../../platform/ecu-identify/variants.json').variants;

const CHANNELS = 'channels';
// the choice for a control unit whose table has none of the app's values: they are never asked
const NONE = 'none';
const UNITS = { '12': 'Engine', '18': 'Gearbox' };

function tableName(table) {
  return NAMES.find(variant => variant.table === table)?.name ?? table;
}

// values: the logical value names in the order of the app's reader table
// builtin: per control unit address, the table the reader's built-in values come from, or '' when they are not used
// Every choice starts as Not selected; detection or the user picks a table.
function sportChannels(values, builtin) {
  const units = Object.keys(builtin);
  const defaults = Object.fromEntries(units.map(ecu => [ecu, '']));
  const used = units.some(ecu => builtin[ecu]);
  // the reader's record carries replies of up to two bytes
  const usable = (name, value) => value && value.bytes >= 1 && value.bytes <= 2 &&
    (value.unit ?? '') === (VALUES[name].unit ?? '') && Number.isFinite(value.mul) && value.div;

  // a value of the table in the reader's line format, or '-' when the table lacks it
  function line(name, table) {
    const value = PROFILES[table]?.values[name];
    if (!usable(name, value)) return '-';
    return [VALUES[name].ecu, value.did, value.bytes, value.mul, value.div, value.add, value.signed ? 1 : 0].join(' ');
  }

  const options = ecu => [
    { value: '', label: 'Not selected' },
    { value: NONE, label: 'Not available in this car' },
    ...Object.entries(PROFILES).filter(([table, profile]) => profile.ecu === ecu &&
      values.some(name => VALUES[name].ecu === ecu && line(name, table) !== '-'))
      .map(([table]) => ({ value: table, label: tableName(table) + ' (' + table + ')' })),
  ];

  const settingsFields = units.map(ecu => ({
    key: ecu, label: UNITS[ecu] + ' control unit table', value: defaults[ecu], options: options(ecu),
    tip: 'The diagnostic table the values are read with. Detect control units chooses it for your car.',
  }));
  const settingsTitle = 'Control unit tables';
  const settingsNote = 'Detect control units picks them for your car. ' + (used ?
    'Not selected uses the N55 values the app has built in.' : 'Not selected leaves the reading from the engine off.');

  // the window sends the fields as settings.dids
  function prepare(settings = {}) {
    settings = settings?.dids ?? settings;
    const chosen = Object.fromEntries(units.map(ecu => [ecu, String(settings[ecu] ?? defaults[ecu])]));
    for (const ecu of units) {
      const known = Object.hasOwn(PROFILES, chosen[ecu]) && PROFILES[chosen[ecu]].ecu === ecu;
      if (chosen[ecu] && chosen[ecu] !== NONE && !known) {
        throw new InstallError('Unknown ' + UNITS[ecu].toLowerCase() + ' control unit table: ' + chosen[ecu]);
      }
    }
    // nothing chosen keeps the built-in table, or no reading at all, so no file is written
    if (units.every(ecu => !chosen[ecu])) return null;
    // a unit left on '' reads its built-in values, or none
    const table = ecu => chosen[ecu] === NONE ? '' : chosen[ecu] || builtin[ecu];
    const lines = values.map(name => line(name, table(VALUES[name].ecu)));
    // Not available for every unit is a choice too: the page shows no engine values instead of the N55 ones
    const unavailable = units.every(ecu => chosen[ecu] === NONE);
    if (!unavailable && lines.every(text => text === '-')) {
      throw new InstallError('The chosen tables have none of the app\'s values.');
    }
    return Buffer.from(lines.join('\n') + '\n');
  }

  // each detected control unit on its own: its table, or Not available when the table has none of the app's
  // values; a unit that did not answer is left out, and units that all answered without values say so
  function fromProfile(profiles) {
    const settings = {};
    const found = units.filter(ecu => profiles?.[ecu]?.table);
    for (const ecu of found) {
      const table = profiles[ecu].table;
      const offered = settingsFields.find(field => field.key === ecu).options.some(o => o.value === table);
      settings[ecu] = offered ? table : NONE;
    }
    if (!found.length) return null;
    const list = key => found.map(ecu => profiles[ecu][key]).join(', ');
    return { table: list('table'), name: list('name'), settings };
  }

  // the tables an installed channels file was written from, or null for a file no choice gives
  function match(text) {
    // no file: the built-in table, which is what the defaults name
    if (text == null) return { ...defaults };
    let combos = [{}];
    for (const field of settingsFields) {
      combos = combos.flatMap(combo => field.options.map(option => ({ ...combo, [field.key]: option.value })));
    }
    return combos.find(combo => {
      try {
        return prepare(combo)?.toString() === text;
      } catch {
        return false;
      }
    }) ?? null;
  }

  return { settingsFields, settingsTitle, settingsNote, prepare, fromProfile, match, manualChoices: false };
}

// the DME values that fill CDS gaps on a Sport page whose reader table is rpm, speed, coolant and oil; off until a
// table is chosen
function fallbackChannels() {
  return sportChannels(['rpm', 'speed', 'coolant', 'oil_temp'], { '12': '' });
}

module.exports = { CHANNELS, fallbackChannels, sportChannels };
