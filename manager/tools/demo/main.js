// SPDX-License-Identifier: GPL-3.0-only
// the Apps Manager with a pretend head unit, for trying every screen without a car: npm run demo
const { app, Menu } = require('electron');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { registerHandlers } = require('#main/ipc');
const { openWindow } = require('#main/window');
const { discoverApps } = require('#main/apps');
const { CHOICES, settings, resetHeadUnit } = require('./state');
const { demoDownloads } = require('./downloads');
const { demoUpdates } = require('./updates');
const { adapters, connect, demoApp, endSession, identifyUnits, restart, search } = require('./head-unit');
const { sshState, unlockSsh, restoreSsh, forceCloseSsh, resetSsh } = require('./ssh');

const root = process.cwd();
const userData = join(app.getPath('temp'), 'mynbt-apps-manager-demo');
const sshDir = join(userData, 'ssh-state');
app.setPath('userData', userData);
const TITLE = 'myNBT Apps Manager ' + require('../../../package.json').version + ' - DEMO, no head unit';
// insertCSS is not bound by the page's style policy and adds nothing to the page's layout
const BADGE = 'body::after { content: "DEMO \\00b7  no head unit"; position: fixed; right: 14px; bottom: 12px; ' +
  'z-index: 9999; pointer-events: none; background: #c62828; color: #fff; font: 600 12px "Segoe UI", sans-serif; ' +
  'padding: 5px 12px; border-radius: 12px; }';

async function startOver(window) {
  endSession();
  await resetSsh(sshDir);
  window.reload();
}

function choiceMenu(key, ids, window) {
  const [label, list] = CHOICES[key];
  return {
    label,
    submenu: list.map(([value, text]) => ({
      label: text, type: 'radio', checked: settings[key] === value,
      click: async () => {
        settings[key] = value;
        if (key === 'start') resetHeadUnit(ids);
        // the session and the window start again, so nothing is left of the previous scenario
        if (key === 'ssh') await startOver(window);
      },
    })),
  };
}

function demoMenu(window, ids) {
  // macOS names the first menu after the app, and its copy and paste shortcuts need an Edit menu
  const mac = process.platform === 'darwin' ? [{ role: 'appMenu' }, { role: 'editMenu' }] : [];
  return Menu.buildFromTemplate([
    ...mac,
    {
      label: 'Demo',
      submenu: [
        ...Object.keys(CHOICES).map(key => choiceMenu(key, ids, window)),
        { type: 'separator' },
        {
          label: 'First run on this PC (shows the disclaimer)',
          click: async () => {
            await fs.rm(join(userData, 'installer-consent.json'), { force: true });
            window.reload();
          },
        },
        { label: 'Start over', click: async () => { resetHeadUnit(ids); await startOver(window); } },
        { type: 'separator' },
        { role: 'toggleDevTools' },
        { role: 'quit' },
      ],
    },
  ]);
}

app.whenReady().then(async () => {
  const apps = new Map([...discoverApps(root)].map(([id, entry]) => [id, demoApp(entry)]));
  const ids = [...apps.keys()];
  resetHeadUnit(ids);
  await resetSsh(sshDir);   // no records left from a previous demo run
  registerHandlers({ root, payload: join(root, 'build/payload'), userData, apps, downloads: demoDownloads(),
    updates: demoUpdates(),
    hostPrompt: (_sender, key) => key.type === 'demo' || require('#main/host-key-dialog').askHostKey(_sender, key),
    lock: (_session, action) => action(),
    manage: (entry, session, log) => ({
      status: () => entry.status(session, log),
      write: (operation, action) => operation === 'uninstall' ? entry.uninstall(session, log) : action(),
    }),
    adapters, findHeadUnit: search, connectHeadUnit: connect, restart, identifyUnits,
    probeSshState: sshState, openSsh: unlockSsh, closeSsh: restoreSsh, forceClose: forceCloseSsh });
  const { window, loaded } = openWindow(root);
  window.on('page-title-updated', event => event.preventDefault());
  window.setTitle(TITLE);
  Menu.setApplicationMenu(demoMenu(window, ids));
  window.setAutoHideMenuBar(false);
  window.setMenuBarVisibility(true);
  window.webContents.on('did-finish-load', () => window.webContents.insertCSS(BADGE));
  return loaded;
}).catch(error => {
  console.error(error.message);
  app.exit(1);
});

app.on('window-all-closed', () => app.quit());
