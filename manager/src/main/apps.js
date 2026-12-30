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

// the looks an app comes in, the default first; each has its own picture, which the window shows before installing, and
// others when the app installs something else for a manual gearbox or for a diesel
function styleList(root, id, styles, variants) {
  if (styles === undefined) return undefined;
  const known = Array.isArray(styles) ? styles.map(style => STYLES.indexOf(style?.id)) : [];
  const valid = known.length > 1 && known.every((place, index) => place > (known[index - 1] ?? -1)) &&
    styles.every(style => ['name', 'image', ...variants].every(key => typeof style[key] === 'string' && style[key]));
  if (!valid) throw new Error(id + '/app.json: bad styles');
  const url = image => pathToFileURL(join(root, image)).href;
  return styles.map(style => ({ id: style.id, name: style.name,
    ...Object.fromEntries(['image', ...variants].map(key => [key, url(style[key])])) }));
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
  // the app has a second payload for a car with a manual gearbox
  const manualGearbox = entry.manualGearbox === true;
  // the app draws another engine speed scale on a diesel
  const diesel = entry.diesel === true;
  const variants = [...(manualGearbox ? ['manualImage'] : []), ...(diesel ? ['dieselImage'] : [])];
  const styles = styleList(root, id, entry.styles, variants);
  // a picture for each combination of choices, by the preview words of the chosen options
  const previews = entry.previews && Object.fromEntries(Object.entries(entry.previews)
    .map(([key, path]) => [key, pathToFileURL(join(root, path)).href]));
  return { ...installer, id, releases, styles, manualGearbox, diesel, name, description, license, engine, controlUnit, order,
    isNew, authors, project, image: pathToFileURL(join(root, image)).href, ...(previews && { previews }) };
}

function discoverApps(root) {
  const apps = new Map(readdirSync(join(root, 'apps'), { withFileTypes: true })
    .filter(entry => entry.isDirectory() && entry.name === 'cylinder-balance') // test build of issue 160 only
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
