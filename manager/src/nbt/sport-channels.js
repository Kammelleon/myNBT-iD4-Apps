// SPDX-License-Identifier: GPL-3.0-only
// the channels file of a Sport app, written from the DID profile of the chosen control unit tables
const { InstallError } = require('./errors');
// MANUAL is a choice without a table: it reads nothing, like Not selected, and is remembered
const { GEARBOX, MANUAL } = require('./gearbox');
const { PROFILES, TABLE_TIP, emptyNote, listed, tableLabel } = require('./profiles');
const VALUES = require('../../../platform/ecu-profiles/values.json').values;

const CHANNELS = 'channels';
const TABLES = 'channels.sgbd';
const UNITS = { '12': 'Engine', '18': 'Gearbox' };

// values: the logical value names in the order of the app's reader table; a list of names takes the first one that the
// chosen table has
// builtin: per control unit address, non-empty when the reader has a built-in table that an install must override, '' when it has none
// also: fixed lines for values that no table names, written behind the others once a table is chosen
// maxBytes: the widest reply that the app's page takes; needs: the value without which a table is not offered
// Every choice starts as Not selected; detection or the user picks a table, and Not selected reads nothing.
function sportChannels(values, builtin, { maxBytes = 2, needs, also = [] } = {}) {
  const units = Object.keys(builtin);
  const defaults = Object.fromEntries(units.map(ecu => [ecu, '']));
  const used = units.some(ecu => builtin[ecu]);
  const usable = (name, value) => value && value.bytes >= 1 && value.bytes <= maxBytes &&
    (value.unit ?? '') === (VALUES[name].unit ?? '') && Number.isFinite(value.mul) && value.div;

  const addressOf = entry => VALUES[[entry].flat()[0]].ecu;

  // a value of the table in the reader's line format, or '-' when the table lacks it
  function line(entry, table) {
    const name = [entry].flat().find(each => usable(each, PROFILES[table]?.values[each]));
    if (!name) return '-';
    const value = PROFILES[table].values[name];
    const row = [VALUES[name].ecu, value.did, value.bytes, value.mul, value.div, value.add, value.signed ? 1 : 0];
    return row.concat(value.at === undefined ? listed(table) ? 'list' : [] : '@' + value.at).join(' ');
  }

  const options = ecu => [
    { value: '', label: 'Not selected' },
    ...(ecu === GEARBOX ? [{ value: MANUAL, label: 'Manual' }] : []),
    ...Object.entries(PROFILES).filter(([table, profile]) => profile.ecu === ecu &&
      (needs ? [needs] : values).some(name => addressOf(name) === ecu && line(name, table) !== '-'))
      .map(([table]) => ({ value: table, label: tableLabel(table) })),
  ];

  const settingsFields = units.map(ecu => ({
    key: ecu, label: UNITS[ecu], value: defaults[ecu], options: options(ecu),
    tip: ecu === GEARBOX ? 'Filled in when you connect. Manual gearbox? Pick Manual.' : TABLE_TIP,
  }));

  // the window sends the fields as settings.dids
  function prepareFiles(settings = {}) {
    settings = settings?.dids ?? settings;
    const chosen = Object.fromEntries(units.map(ecu => [ecu, String(settings[ecu] ?? defaults[ecu])]));
    for (const ecu of units) {
      const known = Object.hasOwn(PROFILES, chosen[ecu]) ? PROFILES[chosen[ecu]].ecu === ecu :
        ecu === GEARBOX && chosen[ecu] === MANUAL;
      if (chosen[ecu] && !known) {
        throw new InstallError('Unknown ' + UNITS[ecu].toLowerCase() + ' control unit table: ' + chosen[ecu]);
      }
    }
    // an app whose reader has no built-in table writes nothing when nothing is chosen, so the reader stays off
    const selected = units.some(ecu => chosen[ecu] && chosen[ecu] !== MANUAL);
    if (!used && !selected) return { channels: null, tables: null };
    // a unit left on Not selected reads none of its values; it never falls back to a built-in table
    const lines = values.map(name => line(name, chosen[addressOf(name)]));
    // a chosen table that has none of the app's values is a mistake; all Not selected is the off state
    if (selected && lines.every(text => text === '-')) {
      throw new InstallError('The chosen tables have none of the app\'s values.');
    }
    return {
      channels: Buffer.from(lines.concat(selected ? also : []).join('\n') + '\n'),
      tables: units.some(ecu => chosen[ecu]) ? Buffer.from(JSON.stringify(chosen) + '\n') : null,
    };
  }

  const prepare = settings => prepareFiles(settings).channels;

  // each detected control unit on its own: its table, or Not selected and a note when the table has none of the
  // app's values; a unit that did not answer is left out
  function fromProfile(profiles) {
    const settings = {};
    const notes = [];
    const found = units.filter(ecu => profiles?.[ecu]?.table);
    for (const ecu of found) {
      const table = profiles[ecu].table;
      const offered = settingsFields.find(field => field.key === ecu).options.some(o => o.value === table);
      settings[ecu] = offered ? table : '';
      notes.push(emptyNote(profiles[ecu], offered));
    }
    if (!found.length) return null;
    const list = key => found.map(ecu => profiles[ecu][key]).join(', ');
    const note = notes.filter(Boolean).join(' ');
    return { table: list('table'), name: list('name'), settings, ...(note && { note }) };
  }

  // the names are written after the channels, so they also stand when a table's values have changed since
  function savedTables(tables) {
    if (!tables) return null;
    try {
      const chosen = JSON.parse(tables);
      return prepareFiles(chosen).tables?.toString() === tables ? chosen : null;
    } catch {
      return null;
    }
  }

  function match(text, tables, detected = {}) {
    if (text == null) return { ...defaults };
    const saved = savedTables(tables);
    if (saved) return saved;
    const lines = text.split('\n');
    if (lines.pop() !== '' || ![values.length, values.length + also.length].includes(lines.length) || (!used && lines.every(s => s === '-'))) return null;
    const result = { ...defaults };
    for (const { key: ecu, options } of settingsFields) {
      // only the saved name tells Manual gearbox from Not selected
      const matches = options.map(option => option.value).filter(table => table !== MANUAL &&
        values.every((name, i) => addressOf(name) !== ecu || line(name, table) === lines[i]));
      if (!matches.length) return null;
      if (matches.length === 1) result[ecu] = matches[0];
      else if (matches.includes(detected[ecu])) result[ecu] = detected[ecu];
      else (result.ambiguous ??= {})[ecu] = matches;
    }
    return result;
  }

  return { settingsFields, prepare, prepareFiles, fromProfile, match,
    manualChoices: false };
}

// the DME values that fill CDS gaps on a Sport page whose reader table is rpm, speed, coolant and oil; off until a
// table is chosen
function fallbackChannels() {
  return sportChannels(['rpm', 'speed', 'coolant', 'oil_temp'], { '12': '' });
}

module.exports = { CHANNELS, TABLES, fallbackChannels, sportChannels };
