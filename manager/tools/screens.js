// SPDX-License-Identifier: GPL-3.0-only
const { app } = require('electron');
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { mkdirSync } = require('node:fs');
const { join } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { registerHandlers } = require('#main/ipc');
const { openWindow } = require('#main/window');
const { FILES, DIRECTORY, FRAMEWORK } = require('#boost/paths');
const { demoDownloads } = require('./demo/downloads');
const { demoUpdates } = require('./demo/updates');
const { SCHEMA, saveState, statePath } = require('#nbt/enet/state');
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
    let discovery = null;
    let logins = 0;
    let unit = null;
    const enet = { huIp: '169.254.199.99', vin: 'WBAXX1234567890AB', identity: ['HWEL'] };
    const prompts = [];
    const fingerprint = 'SHA256:' + 'A'.repeat(43);
    registerHandlers({
      root, payload, userData: consent, downloads: demoDownloads(), updates: demoUpdates(),
      adapters: () => [],
      hostPrompt: async (_sender, details) => { prompts.push(details); return true; },
      probeSshState: async () => {
        if (!unit) throw new Error('No ENET gateway answered (screens).');
        return { ...enet, ...unit };
      },
      openSsh: async ({ stateDir }) => {
        await saveState(statePath(stateDir), { schema: SCHEMA, created_utc: new Date().toISOString(), vin: enet.vin,
          identity: enet.identity, hu_ip: enet.huIp, debug_initial: 0, ssh_tcp_initial: 'refused', phase: 'opened' },
        { create: true });
        unit = { port: 'open', debug: 1 };
        return { ...enet, banner: 'SSH-2.0-screens' };
      },
      closeSsh: async () => {
        unit = { port: 'refused', debug: 0 };
        return { ...enet, port: 'refused' };
      },
      forceClose: async () => {
        unit = { port: 'refused', debug: 0 };
        return { ...enet, port: 'refused' };
      },
      confirmForceClose: async () => true,
      findHeadUnit: async () => discovery,
      connectHeadUnit: async ({ user, host, port, verifyHostKey }, log) => {
        logins++;
        await verifyHostKey({ fingerprint, type: 'ssh-rsa' }, new AbortController().signal);
        log('SSH ' + user + '@' + host + ':' + port + '  host key ssh-rsa ' + fingerprint);
        return {
          execute(command, how) {
            if (command === 'uname -s; uname -m; uname -r') {
              return { code: 0, stdout: Buffer.from('QNX\nx86pc\n6.5.0\n'), stderr: Buffer.alloc(0) };
            }
            if (command === "test -d '/var/opt/hmi/data/rw'") {
              return { code: 0, stdout: Buffer.alloc(0), stderr: Buffer.alloc(0) };
            }
            return fake.execute(command, how);
          },
          close: () => fake.close(),
        };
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
    await evaluate("document.querySelector('#adapter-field .hint').dataset.open = ''");
    await delay(500);
    await save('tooltip');
    await evaluate("delete document.querySelector('#adapter-field .hint').dataset.open");
    const click = id => evaluate(`document.querySelector('#${id}').click()`);
    const shown = id => evaluate(`document.querySelector('#${id}').offsetParent !== null`);
    const status = text => until(`document.querySelector('#connection-state').textContent.startsWith('${text}')`);
    for (const id of ['host', 'port', 'user', 'password', 'connect', 'ssh-check', 'ssh-unlock', 'ssh-restore']) {
      assert.equal(await shown(id), false, id);
    }
    await click('manual');
    assert.equal(await evaluate('document.activeElement.id'), 'host');
    await save('manual');
    await click('search');
    await until("!document.querySelector('#connection-notice').hidden");
    await save('not-found');

    const password = "document.querySelector('[name=password]')";
    discovery = { host: '169.254.199.98', port: 22 };
    await evaluate(password + ".value = 'discard'");
    await click('search');
    await status('SSH server found');
    assert.equal(await evaluate("document.querySelector('#host').value"), discovery.host);
    assert.equal(await evaluate(password + '.value'), '');
    await save('manual-found');
    await click('back-to-start');

    unit = { port: 'refused', debug: 0 };
    await click('auto-connect');
    await status('Unit locked');
    assert.equal(await evaluate('document.activeElement.id'), 'ssh-unlock');
    assert.equal(await shown('password'), false);
    await save('unit-locked');
    await click('ssh-unlock');
    await until("document.querySelector('#ssh-unlock-confirm').open");
    await save('ssh-open-question');
    await click('ssh-unlock-confirm-button');
    await status('Unit unlocked');
    assert.equal(await evaluate('document.activeElement.id'), 'password');
    for (const id of ['host', 'port', 'user', 'adapter', 'ssh-unlock', 'ssh-restore', 'ssh-force-close']) {
      assert.equal(await shown(id), false, id);
    }
    await save('unit-unlocked');
    assert.equal(logins, 0);

    const signIn = async () => {
      await evaluate(password + ".value = 'secret'");
      await click('connect');
      await status('Connected');
      assert.equal(await evaluate(password + '.value'), '');
    };
    await signIn();
    assert.deepEqual(prompts.map(prompt => prompt.action), ['confirm']);
    assert.ok(await shown('ssh-restore'));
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
    await status('Not connected');
    await until("document.querySelector('#update').disabled && !document.querySelector('#auto-connect').disabled");
    await save('disconnected-again');

    await click('auto-connect');
    await status('Unit unlocked');
    await signIn();
    await click('ssh-restore');
    await until("document.querySelector('#ssh-restore-confirm').open");
    await save('ssh-close-question');
    await click('ssh-restore-confirm-button');
    await until("document.querySelector('#connection-notice strong').textContent === 'SSH is closed'");
    assert.ok(await shown('auto-connect'));
    await save('ssh-closed');
    unit = { port: 'refused', debug: 0 };
    await click('manual');
    await click('ssh-check');
    await status('Unit locked');
    assert.ok(await shown('host'));
    assert.equal(await shown('password'), false);
    await save('manual-locked');
    window.destroy();
  } finally {
    await fs.rm(workDir, { recursive: true, force: true });
  }
}

app.whenReady().then(screenshots).then(() => app.exit(0)).catch(error => {
  console.error(error.message);
  app.exit(1);
});
