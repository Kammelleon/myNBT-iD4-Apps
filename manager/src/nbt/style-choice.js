// SPDX-License-Identifier: GPL-3.0-only
// the look an app was installed with. Each is a payload of its own; the word in the app's folder tells the Manager which.
const { join } = require('node:path');
const { InstallError } = require('./errors');

const STYLE = 'style';
const STYLES = ['basic', 'gauges', 'bars', 'classic'];

// the first style of app.json is the default; an app with a single look has no list
function chosenStyle(app, style) {
  if (!app.styles) return null;
  const found = style == null ? app.styles[0] : app.styles.find(({ id }) => id === style);
  if (!found) throw new InstallError('Unknown style: ' + style);
  return found.id;
}

// the default style lies in the app's payload folder and every other one in a folder of its own inside it
function styleFolder(app, folder, style) {
  const chosen = chosenStyle(app, style);
  return chosen === null || chosen === app.styles[0].id ? folder : join(folder, chosen);
}

function prepareStyle(settings) {
  const style = settings?.style;
  if (style == null) return null;
  if (!STYLES.includes(style)) throw new InstallError('Unknown style: ' + style);
  return Buffer.from(style + '\n');
}

// null for an app from before there was a choice
function parseStyle(data) {
  const text = data == null ? '' : data.toString('latin1');
  return STYLES.find(style => text === style + '\n' || text === style) ?? null;
}

module.exports = { STYLE, STYLES, chosenStyle, styleFolder, prepareStyle, parseStyle };
