// SPDX-License-Identifier: GPL-3.0-only
// the DID profiles of the detected control units, from platform/ecu-profiles/profiles.json
const DATA = require('../../../platform/ecu-profiles/profiles.json');
const NAMES = require('../../../platform/ecu-identify/variants.json').variants;

// one profile per control unit address that answered with a known table; a table without DIDs has no values, and so
// has a unit that answered with an index no table names, so no app reads it with another engine's DIDs
function profilesFor(units) {
  const found = {};
  for (const unit of units ?? []) {
    if (unit.status === 'unknown' && /^[0-9A-F]{6}$/.test(unit.index ?? '')) {
      found[unit.ecu] = { table: 'index ' + unit.index, name: 'an unknown ' + unit.unit, values: {} };
    }
    if (unit.status !== 'known') continue;
    const profile = Object.hasOwn(DATA.profiles, unit.table) ? DATA.profiles[unit.table] : null;
    if (profile && profile.ecu !== unit.ecu) continue;
    found[unit.ecu] = { table: unit.table, name: unit.name, values: profile?.values ?? {} };
  }
  return found;
}

// settings each app can take from the profiles, for the apps that say how
function suggestions(apps, profiles) {
  const result = {};
  for (const [id, app] of apps) {
    const suggestion = typeof app.fromProfile === 'function' ? app.fromProfile(profiles) : null;
    if (suggestion) result[id] = suggestion;
  }
  return result;
}

// what the user has to know when a detected unit leaves an app without its values
function emptyNote({ name }, offered) {
  return offered ? '' : 'This version has no values for ' + name + ', so they stay n/a.';
}

// does the unit give its values only through the temporary list?
function listed(table) {
  return Object.hasOwn(DATA.profiles, table ?? '') && DATA.profiles[table].direct === false;
}

// every table an app can take its settings from, for choosing one by hand
function choices(app) {
  if (typeof app.fromProfile !== 'function' || app.manualChoices === false) return undefined;
  const list = [];
  for (const [table, profile] of Object.entries(DATA.profiles)) {
    const name = NAMES.find(variant => variant.table === table)?.name ?? table;
    const suggestion = app.fromProfile({ [profile.ecu]: { table, name, values: profile.values } });
    if (suggestion) list.push(suggestion);
  }
  return list;
}

module.exports = { PROFILES: DATA.profiles, choices, emptyNote, listed, profilesFor, suggestions };
