// SPDX-License-Identifier: GPL-3.0-only
const { app } = require('electron');
const fs = require('node:fs/promises');
const { mkdirSync } = require('node:fs');
const { join } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { registerHandlers } = require('#main/ipc');
const { openWindow } = require('#main/window');
const { FILES, DIRECTORY, FRAMEWORK } = require('#boost/paths');
const { demoDownloads } = require('./demo/downloads');
const { demoUpdates } = require('./demo/updates');
const { FakeHeadUnit } = require('./fake-head-unit');
const { elf, fakePayload } = require('./fake-payload');

const root = process.cwd();
const output = join(root, 'build/screens');
const work = join(root, 'build/screens-work');
const profile = join(work, 'profile');
mkdirSync(profile, { recursive: true });
app.setPath('userData', profile);
app.setPath('sessionData', profile);
app.setPath('crashDumps', profile);
app.commandLine.appendSwitch('disable-background-networking');
app.commandLine.appendSwitch('force-device-scale-factor', '1');
app.disableHardwareAcceleration();

async function screenshots() {
  const workDir = await fs.mkdtemp(join(work, 'run-'));
  const consent = join(workDir, 'consent');
  const payload = join(workDir, 'payload');
  const fake = new FakeHeadUnit(join(workDir, 'car'));
  try {
    await fs.mkdir(output, { recursive: true });
    await fake.seed();
    await fakePayload(join(payload, 'boost-and-torque'));
    await fakePayload(join(payload, 'boost-and-torque/bars'), 'bars');
    registerHandlers({
      root, payload, userData: consent, downloads: demoDownloads(), updates: demoUpdates(),
      findHeadUnit: async () => null,
      connectHeadUnit: async ({ user, host, port }, log) => {
        log('SSH ' + user + '@' + host + ':' + port + '  host key ssh-rsa ' + '0'.repeat(32));
        return fake;
      },
    });

    const { window, loaded } = openWindow(root, { offscreen: true });
    await loaded;
    const evaluate = script => window.webContents.executeJavaScript(script);
    async function until(condition) {
      for (let tries = 0; tries < 200; tries += 1) {
        if (await evaluate(condition)) return;
        await delay(50);
      }
      throw new Error('Screenshot state unavailable: ' + condition);
    }
    async function save(name) {
      await evaluate('window.scrollTo(0, 0)');
      await delay(100);
      const capture = await window.webContents.capturePage();
      if (capture.isEmpty()) throw new Error('Screenshot is empty: ' + name);
      await fs.writeFile(join(output, name + '.png'), capture.toPNG());
      console.log('Saved build/screens/' + name + '.png');
    }
    await until("document.querySelector('#disclaimer').open");
    await save('disclaimer');
    await evaluate("document.querySelectorAll('.disclaimer-checks input').forEach(box => box.click()); " +
      "document.querySelector('#disclaimer-agree').click()");
    await until("document.querySelector('#ssh-note').open");
    await save('ssh-note');
    await evaluate("document.querySelector('#ssh-note-ok').click()");
    await until("!document.querySelector('#disclaimer').open && !document.querySelector('#ssh-note').open");

    await until("!document.querySelector('#intro').hidden && document.querySelector('.app-card')");
    const phase = name => until(`document.querySelector('#manager-update').dataset.phase === '${name}'`);
    const yes = "document.querySelector('#manager-update-yes').click()";
    await phase('offered');
    await evaluate("document.querySelector('#manager-update-changes').open = true");
    await save('manager-update');
    await evaluate(yes);
    await until("document.querySelector('#manager-update-bar').value >= 50");
    await save('manager-update-download');
    await phase('ready');
    await save('manager-update-ready');
    await evaluate(yes);
    await phase('failed');
    await save('manager-update-failed');
    await evaluate("document.querySelector('#manager-update-no').click()");
    // the start screen is captured whole, so every app card shows
    const extra = await evaluate("Math.max(...[...document.querySelectorAll('*')].map(e => e.scrollHeight - e.clientHeight))");
    window.setContentSize(1040, 680 + extra);
    await delay(200);
    await save('start');
    window.setContentSize(1040, 680);
    await delay(200);
    for (const id of ['boost-sport', 'xdrive']) {
      await evaluate(`document.querySelector('.app-card[data-id=${id}]').click()`);
      await until("!document.querySelector('#app').hidden && document.querySelector('#app-image').naturalWidth > 0");
      await save(id);
      await evaluate("document.querySelector('#back').click()");
    }
    await evaluate("document.querySelector('.app-card[data-id=boost-and-torque]').click()");
    await until("!document.querySelector('#app').hidden && document.querySelector('#app-image').naturalWidth > 0");
    await save('disconnected');
    const style = async id => {
      await evaluate(`document.querySelector('#style-list input[value=${id}]').click()`);
      await until(`document.querySelector('#app-image').src === document.querySelector('.style-card:has(input[value=${id}]) img').src ` +
        "&& document.querySelector('#app-image').complete");
    };
    await style('bars');
    await save('style-bars');
    await style('basic');
    await evaluate("(() => { const row = document.querySelector('#actions .buttons'); const box = document.querySelector('#update').getBoundingClientRect(); " +
      "row.dispatchEvent(new PointerEvent('pointermove', { clientX: box.left + 40, clientY: box.top + 18, bubbles: true })); })()");
    await save('disconnected-pointer');
    await evaluate("document.querySelector('#actions .buttons').dispatchEvent(new PointerEvent('pointerleave'))");
    // an offscreen window never has focus or a pointer, so the tooltip is opened directly
    await evaluate("document.querySelectorAll('.hint')[1].dataset.open = ''");
    await delay(500);
    await save('tooltip');
    await evaluate("delete document.querySelectorAll('.hint')[1].dataset.open");
    await evaluate("document.querySelector('#search').click()");
    await until("!document.querySelector('#connection-notice').hidden");
    await save('not-found');

    await evaluate("document.querySelector('#connection').requestSubmit()");
    await until("document.querySelector('#connection-state').textContent === 'Connected'");
    await save('connected-not-installed');

    const pause = Promise.withResolvers();
    fake.beforeCommand = command => command === "cat > '" + DIRECTORY + '/' + FILES[2] + ".tmp'" ? pause.promise : undefined;
    const installButton = "document.querySelector('[data-operation=install]')";
    await evaluate(installButton + '.click()');
    try {
      await until("document.querySelector('#steps [aria-current=step]')?.textContent === 'Copy files (2/7)'");
      await save('installing');
    } finally {
      pause.resolve();
      fake.beforeCommand = null;
    }

    await until("document.querySelector('#message strong').textContent === 'Installed'");
    await save('installed');
    await style('bars');
    await until("document.querySelector('#install').textContent === 'Change style'");
    await save('style-change');
    await evaluate(installButton + '.click()');
    await until("document.querySelector('#message strong').textContent === 'Installed' && !document.querySelector('.style-card:has(input[value=bars]) .badge').hidden");
    await save('style-changed');
    await evaluate("document.querySelector('#tools').open = true; document.querySelector('#tools').scrollIntoView()");
    await save('tools');
    await evaluate("document.querySelector('#tools').open = false; window.scrollTo(0, 0)");

    await fs.writeFile(fake.path(DIRECTORY + '/' + FILES[0]), Buffer.from('older build'));
    await evaluate("document.querySelector('#update').click()");
    await until("document.querySelector('#update').textContent === 'Update'");
    await save('update-available');
    await fs.writeFile(fake.path(FRAMEWORK['libCoreFramework.A.so']), elf([], ['core_export']));
    await evaluate("document.querySelector('#update').click()");
    await until("document.querySelector('#message strong').textContent === \"This head unit isn't supported\"");
    await save('error');

    await evaluate("document.querySelector('#connect').click()");
    await until("document.querySelector('#connection-state').textContent === 'Not connected' && " +
      "document.querySelector('#connect').textContent === 'Connect' && document.querySelector('#update').disabled");
    await save('disconnected-again');
    window.destroy();
  } finally {
    await fs.rm(workDir, { recursive: true, force: true });
  }
}

app.whenReady().then(screenshots).then(() => app.exit(0)).catch(error => {
  console.error(error.message);
  app.exit(1);
});
