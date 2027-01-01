// SPDX-License-Identifier: GPL-3.0-only
// builds the phone's page from the Manager's own one: other lines in its head, everything else as it is
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { ROOT, packed } = require('./manager-files');
const { WORDS, replaceOnce, reword } = require('./wording');

const PAGE = 'manager/src/renderer/';
const RENDERER = join(ROOT, PAGE);
const OWN = join(ROOT, 'mobile/www');
const FIRST_SCRIPT = '  <script defer src="explain.js"></script>\n';
const PHONE_SCRIPTS = ['status-bar.js', 'installer.js', 'preload.js', 'permission.js', 'dialog.js', 'ios-question.js',
  'screens.js', 'keep-open.js', 'back.js', 'records.js'];
const LAST_SCRIPT = '  <script defer src="app.js"></script>\n';

function phoneHead(html, { transport, connect }) {
  const lines = [
    ['<html lang="en">', '<html lang="en" data-appearance="auto">'],
    ['content="width=device-width, initial-scale=1"',
      'content="width=device-width, initial-scale=1, viewport-fit=cover"'],
    ["img-src 'self' file: data:;", "img-src 'self' data:;" + (connect ? " connect-src 'self';" : '')],
    ['  <link rel="stylesheet" href="styles.css">\n',
      '  <link rel="stylesheet" href="styles.css">\n  <link rel="stylesheet" href="phone.css">\n'],
    [FIRST_SCRIPT, [transport, ...PHONE_SCRIPTS].map(name => `  <script defer src="${name}"></script>\n`).join('') +
      FIRST_SCRIPT],
    [LAST_SCRIPT, LAST_SCRIPT + '  <script defer src="phone.js"></script>\n'],
  ];
  return lines.reduce((text, [from, to]) => replaceOnce('index.html', text, from, to), html);
}

async function buildPage(target, { transport = 'transport-phone.js', connect = false, more } = {}) {
  await fs.mkdir(target, { recursive: true });
  await fs.cp(RENDERER, target, { recursive: true });
  await fs.cp(OWN, target, { recursive: true });
  if (more) await fs.cp(more, target, { recursive: true });
  for (const file of Object.keys(WORDS).filter(name => name.startsWith(PAGE))) {
    const text = reword(file, await fs.readFile(join(ROOT, file), 'utf8'));
    const name = file.slice(PAGE.length);
    await fs.writeFile(join(target, name), name === 'index.html' ? phoneHead(text, { transport, connect }) : text);
  }
  // preload.js runs as it is; only its require is the phone's
  const preload = await fs.readFile(join(ROOT, 'manager/src/main/preload.js'), 'utf8');
  await fs.writeFile(join(target, 'preload.js'), `(require => {\n${preload}\n})(window.phoneBridge.require);\n`);
  for (const file of await packed()) {
    if (file.startsWith('docs/images/')) await fs.cp(join(ROOT, file), join(target, 'pictures', file));
  }
}

module.exports = { buildPage };
