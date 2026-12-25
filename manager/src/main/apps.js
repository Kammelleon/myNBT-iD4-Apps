// SPDX-License-Identifier: GPL-3.0-only
const { existsSync, readFileSync, readdirSync } = require('node:fs');
const { join } = require('node:path');
const { pathToFileURL } = require('node:url');
const { appDates } = require('./app-dates');
const { STYLES } = require('#nbt/style-choice');

const FIELDS = ['name', 'description', 'image', 'license'];

// an app can be installed from the releases its own project publishes on GitHub, instead of from this build
function releaseSource(id, { repository, asset }) {
  if (!/^[A-Za-z0-9-]+\/[A-Za-z0-9._-]+$/.test(repository ?? '') || !/^[A-Za-z0-9._-]+\.zip$/.test(asset ?? '')) {
    throw new Error(id + '/app.json: bad releases');
  }
  return { repository, asset };
}

// the looks an app comes in, the default first; each has its own picture, which the window shows before installing
function styleList(root, id, styles) {
  if (styles === undefined) return undefined;
  const known = Array.isArray(styles) ? styles.map(style => STYLES.indexOf(style?.id)) : [];
  const valid = known.length > 1 && known.every((place, index) => place > (known[index - 1] ?? -1)) &&
    styles.every(({ name, image }) => [name, image].every(text => typeof text === 'string' && text));
  if (!valid) throw new Error(id + '/app.json: bad styles');
  return styles.map(({ id: style, name, image }) => ({ id: style, name, image: pathToFileURL(join(root, image)).href }));
}

// every apps/<id>/app.json is one app; an app without an installer yet is not offered
function readApp(root, id) {
  const folder = join(root, 'apps', id);
  const file = join(folder, 'app.json');
  if (!existsSync(file)) return null;
  const entry = JSON.parse(readFileSync(file, 'utf8'));
  for (const field of FIELDS) {
    if (typeof entry[field] !== 'string' || !entry[field]) throw new Error(id + '/app.json: no ' + field);
  }
  if (!entry.installer) return null;
  if (!/^installer\/[a-z0-9-]+\.js$/.test(entry.installer)) throw new Error(id + '/app.json: bad installer path');
  const installer = require(join(folder, entry.installer));
  const { name, description, image, license } = entry;
  // an app that reads values only one engine control unit is known to have names that engine
  const engine = typeof entry.engine === 'string' && entry.engine ? entry.engine : undefined;
  const controlUnit = engine && typeof entry.controlUnit === 'string' && entry.controlUnit ? entry.controlUnit : undefined;
  const order = Number.isInteger(entry.order) ? entry.order : Infinity;
  // the version an app first came with; the window shows it first in that version
  const isNew = entry.since === require(join(root, 'package.json')).version;
  // the people behind the app, each with a GitHub login for the link to their profile
  const authors = Array.isArray(entry.authors) ? entry.authors.filter(author =>
    typeof author?.name === 'string' && author.name && /^[A-Za-z0-9](?:[A-Za-z0-9-]{0,38})$/.test(author.github ?? ''))
    .map(({ name, github }) => ({ name, github })) : [];
  const project = typeof entry.project === 'string' && /^https:\/\/github\.com\/[A-Za-z0-9/._-]+$/.test(entry.project) ?
    entry.project : undefined;
  const releases = entry.releases && releaseSource(id, entry.releases);
  const styles = styleList(root, id, entry.styles);
  return { ...installer, id, releases, styles, name, description, license, engine, controlUnit, order, isNew, authors, project,
    image: pathToFileURL(join(root, image)).href };
}

function discoverApps(root) {
  const apps = new Map(readdirSync(join(root, 'apps'), { withFileTypes: true })
    .filter(entry => entry.isDirectory() && /^[a-z0-9-]+$/.test(entry.name))
    .map(({ name: id }) => [id, readApp(root, id)])
    .filter(([, app]) => app)
    // app.json's order; apps without one follow by folder name
    .sort(([a, x], [b, y]) => x.order - y.order || (a < b ? -1 : 1)));
  const dates = appDates(root, [...apps.keys()]);
  for (const [id, app] of apps) {
    app.changed = dates[id];
    // an app from its own project's releases shows their dates instead
    if (!app.releases) app.updated = dates[id];
  }
  return apps;
}

module.exports = { discoverApps };
