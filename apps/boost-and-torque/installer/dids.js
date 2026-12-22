// SPDX-License-Identifier: GPL-3.0-only
// the engine control unit values nbt_boost reads, kept in the plugin's dids file; empty until detection or the user fills them
const { InstallError } = require('#nbt/errors');

const DIDS = 'dids';
const FIELDS = [
  { key: 'ecu', label: 'Control unit address', value: '', max: 0xFF, required: true,
    tip: 'Diagnostic address of the engine control unit, in hex. 12 for BMW petrol and diesel engines.' },
  { key: 'live', label: 'Boost pressure DID', value: '', max: 0xFFFF, required: true,
    tip: 'DID with the absolute pressure before the throttle (boost pressure), in hex.' },
  { key: 'liveScale', label: 'Boost hPa per unit', value: '', required: true,
    tip: 'What one raw unit of the boost DID is worth in hPa (mbar). The reply must be two bytes.' },
  { key: 'ambient', label: 'Ambient pressure DID', value: '', max: 0xFFFF, required: true,
    tip: 'DID with the outside air pressure, in hex. Boost is the boost pressure minus this one.' },
  { key: 'ambientScale', label: 'Ambient hPa per unit', value: '', required: true,
    tip: 'What one raw unit of the ambient DID is worth in hPa (mbar). The reply must be two bytes.' },
];
const DEFAULTS = Object.fromEntries(FIELDS.map(({ key, value }) => [key, value]));

function id(text, max) {
  return /^[0-9a-fA-F]{1,4}$/.test(text) && Number.parseInt(text, 16) > 0 && Number.parseInt(text, 16) <= max;
}

function scale(text) {
  const match = /^(\d{1,3})(?:\.(\d{1,7}))?$/.exec(text);
  const value = match && Number(match[1]) + Number('0.' + (match[2] ?? '0'));
  return Boolean(match) && value > 0 && value <= 100;
}

// the same rules nbt_boost applies, so a line the reader would refuse is never written
function profileLine(values = DEFAULTS) {
  const v = Object.fromEntries(FIELDS.map(({ key }) => [key, String(values[key] ?? '').trim()]));
  for (const field of FIELDS) {
    if (!(field.max ? id(v[field.key], field.max) : scale(v[field.key]))) {
      throw new InstallError(field.label + ' is not valid: ' + (v[field.key] || 'empty'));
    }
  }
  if (Number.parseInt(v.live, 16) === Number.parseInt(v.ambient, 16)) {
    throw new InstallError('The boost and ambient pressure DIDs must differ.');
  }
  return [v.ecu, v.live, v.liveScale, v.ambient, v.ambientScale].join(' ') + '\n';
}

function parseProfile(text) {
  const parts = text?.trim().split(/\s+/);
  if (parts?.length !== FIELDS.length) return null;
  const values = Object.fromEntries(FIELDS.map(({ key }, index) => [key, parts[index]]));
  try {
    profileLine(values);
    return values;
  } catch {
    return null;
  }
}

// the form values from a detected engine profile: both pressures must be unsigned two-byte readings in hPa
function fromProfile(profiles) {
  const engine = profiles?.['12'];
  const live = engine?.values.boost_abs;
  const ambient = engine?.values.ambient;
  const usable = value => value && value.bytes === 2 && !value.signed && value.add === 0 && value.unit === 'hpa';
  if (!usable(live) || !usable(ambient)) return null;
  const scale = value => String(Number((value.mul / value.div).toFixed(7)));
  const settings = { ecu: '12', live: live.did, liveScale: scale(live), ambient: ambient.did, ambientScale: scale(ambient) };
  try {
    profileLine(settings);
  } catch {
    return null;
  }
  return { table: engine.table, name: engine.name, settings };
}

module.exports = { DEFAULTS, DIDS, FIELDS, fromProfile, parseProfile, profileLine };
