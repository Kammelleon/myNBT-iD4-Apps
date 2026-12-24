// SPDX-License-Identifier: GPL-3.0-only
// the engine tables and pressure profiles supported by nbt_boost
const { InstallError } = require('#nbt/errors');
const { choices, emptyNote, listed } = require('#nbt/profiles');

const DIDS = 'dids';
const TABLE = 'dids.sgbd';
const COLUMNS = ['ecu', 'live', 'liveScale', 'ambient', 'ambientScale'];
// ends the line of an engine that gives both pressures only through its temporary list
const LIST = 'list';

function id(text, max) {
  return /^[0-9a-fA-F]{1,4}$/.test(text) && Number.parseInt(text, 16) > 0 && Number.parseInt(text, 16) <= max;
}

function scale(text) {
  const match = /^(\d{1,3})(?:\.(\d{1,7}))?$/.exec(text);
  const value = match && Number(match[1]) + Number('0.' + (match[2] ?? '0'));
  return Boolean(match) && value > 0 && value <= 100;
}

// the same rules nbt_boost applies, so a line the reader would refuse is never written
function profileLine(values = {}) {
  const parts = COLUMNS.map(key => String(values[key] ?? '').trim());
  const [ecu, live, liveScale, ambient, ambientScale] = parts;
  if (!id(ecu, 0xFF) || !id(live, 0xFFFF) || !id(ambient, 0xFFFF) || !scale(liveScale) || !scale(ambientScale)) {
    throw new InstallError('The boost pressure profile is not valid.');
  }
  if (Number.parseInt(live, 16) === Number.parseInt(ambient, 16)) {
    throw new InstallError('The boost and ambient pressure DIDs must differ.');
  }
  return parts.concat(values.list ? LIST : []).join(' ') + '\n';
}

function parseProfile(text) {
  const parts = text?.trim().split(/\s+/) ?? [];
  const list = parts.at(-1) === LIST;
  if (parts.length !== COLUMNS.length + (list ? 1 : 0)) return null;
  const values = Object.fromEntries(COLUMNS.map((key, index) => [key, parts[index]]));
  if (list) values.list = true;
  try {
    profileLine(values);
    return values;
  } catch {
    return null;
  }
}

function fromProfile(profiles) {
  const engine = profiles?.['12'];
  const live = engine?.values?.boost_abs;
  const ambient = engine?.values?.ambient;
  const usable = value => value && value.bytes === 2 && !value.signed && value.add === 0 && value.unit === 'hpa';
  if (!usable(live) || !usable(ambient)) return null;
  const scale = value => String(Number((value.mul / value.div).toFixed(7)));
  const settings = { ecu: '12', live: live.did, liveScale: scale(live),
    ambient: ambient.did, ambientScale: scale(ambient), ...(listed(engine.table) && { list: true }) };
  try {
    profileLine(settings);
  } catch {
    return null;
  }
  return { table: engine.table, name: engine.name, settings };
}

const tables = choices({ fromProfile });
const lines = new Map(tables.map(({ table, settings }) => [table, profileLine(settings)]));
const TABLE_FIELD = {
  key: '12', label: 'Engine control unit table', value: '',
  options: [
    { value: '', label: 'Not selected' },
    ...tables.map(({ table, name }) => ({ value: table, label: name + ' (' + table + ')' })),
  ],
  tip: 'The diagnostic table for boost and ambient pressure. Detect control units chooses it for your car.',
};

function detectTable(profiles) {
  const engine = profiles?.['12'];
  if (!engine?.table) return null;
  const { table, name } = engine;
  const note = emptyNote(engine, lines.has(table));
  return { table, name, settings: { 12: lines.has(table) ? table : '' }, ...(note && { note }) };
}

function prepareProfile(settings) {
  const table = (settings?.dids ?? settings)?.['12'] ?? '';
  if (table === '') return { dids: null, table: null };
  if (!lines.has(table)) throw new InstallError('Unknown engine control unit table: ' + table);
  return { dids: Buffer.from(lines.get(table)), table: Buffer.from(table + '\n') };
}

// several engine tables share the same pressure DIDs and scales; the saved name is written after them, so it also
// stands when a table's values have changed since
function matchTable(profile, saved, detected) {
  if (!profile) return '';
  const line = profileLine(profile);
  if (lines.has(saved)) return saved;
  if (lines.get(detected) === line) return detected;
  const matches = tables.filter(({ table }) => lines.get(table) === line);
  return matches.length === 1 ? matches[0].table : '';
}

module.exports = { DIDS, TABLE, TABLE_FIELD, detectTable, fromProfile, matchTable, parseProfile, prepareProfile,
  profileLine };
