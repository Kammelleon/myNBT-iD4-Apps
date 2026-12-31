// SPDX-License-Identifier: GPL-3.0-only
// startup state, page and reader logs, staging, removal and the Manager entry of an app with a Sport page
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { check } = require('./page-install');
const { removeLogs, saveLogs } = require('./page-logs');
const { sportRemote } = require('./sport-page');
const { chosenPayload, payloads, styleFolder } = require('./style-choice');
const { FIELD } = require('./units-setting');

function sportStatus(paths, channels = null, units = true) {
  const { FLAGS, LIBRARY, MANAGED, MANIFEST, NAME, managedPath } = paths;

  async function status(nbt, log = console.log) {
    const present = await nbt.directoryExists();
    const manifest = present && await nbt.exists(managedPath(MANIFEST), '-f');
    // the page's library without its manifest: an install or uninstall that was cut short, shown as Incomplete
    const installed = manifest || (present && await nbt.exists(managedPath(LIBRARY), '-f'));
    const flags = {};
    for (const name of FLAGS) {
      flags[name] = present && await nbt.exists(managedPath(name));
      log(name + ' = ' + (flags[name] ? 'present' : 'absent'));
    }
    if (!manifest) flags.armed = false;
    // as on the head unit, a display proof outweighs the attempt left next to it by a power cut
    const interrupted = flags.active && !flags.displayed;
    const proven = installed && flags.armed && flags.proven && !flags.disabled && !interrupted;
    const { ambiguous, ...tables } = channels && installed ? await nbt.readChannels() ?? {} : {};
    for (const [ecu, candidates] of Object.entries(ambiguous ?? {})) {
      log(NAME + ' ECU ' + ecu + ' matches multiple tables (' + candidates.join(', ') + '). Run Detect control units.');
    }
    const asked = channels || units || paths.CHOICES.length;
    const dids = installed && asked ? { ...tables, ...await nbt.readChoices(),
      ...(units && { units: await nbt.readUnits() }) } : null;
    const style = installed ? await nbt.readStyle() : null;
    const language = installed ? await nbt.readLanguage() : null;
    return { installed, flags, proven, ...(dids && { dids }), ...(ambiguous && { ambiguous }),
      ...(style && { style }), ...(language && { language }) };
  }

  async function uninstall(nbt, log = console.log) {
    if (await nbt.directoryExists()) {
      await nbt.validateFiles();
      await nbt.remove('armed');
      await nbt.remove(MANIFEST);
      for (const name of MANAGED) {
        if (name !== MANIFEST && name !== 'active' && name !== 'armed') await nbt.remove(name);
      }
      if (await nbt.exists(managedPath('active'))) log('Keeping the active marker until reinstall.');
      else await nbt.removeDirectory();
    }
    await removeLogs(nbt);
    log(NAME + ' is uninstalled.');
  }

  return { status, saveLogs, uninstall };
}

// copies the checked files and the local symbol map where the Apps Manager takes them from
async function stageSport(paths, loadPayload, source, target) {
  const { files } = await loadPayload(source, true);
  const symbols = await fs.readFile(join(source, 'symbols.txt'));
  await fs.mkdir(target, { recursive: true });
  for (const name of paths.OBSOLETE) await fs.rm(join(target, name), { force: true });
  for (const [name, data] of Object.entries(files)) await fs.writeFile(join(target, name), data);
  await fs.writeFile(join(target, 'symbols.txt'), symbols);
}

// stage.js of each app: every payload that app.json names
function stageBuild(id, paths, loadPayload) {
  const build = join(__dirname, '../../../build');
  const target = join(build, 'payload', id);
  const app = require(join(build, '../apps', id, 'app.json'));
  Promise.all(payloads(app).map(({ style, dids }) => {
    const folder = styleFolder(app, target, style, dids);
    const page = folder === target ? 'page' : 'page-' + chosenPayload(app, style, dids);
    return stageSport(paths, loadPayload, join(build, id, page, 'payload'), folder);
  }))
    .then(() => console.log('Staged ' + target)).catch(error => {
      console.error(error.message);
      process.exitCode = 1;
    });
}

// what the Apps Manager calls for an app with a Sport page
// units: false for a page that shows nothing in metric or imperial units, so the Manager does not ask
function sportDescriptor(paths, loadPayload, validatePayload, channels = null, { units = true } = {}) {
  const SportRemote = sportRemote(paths, validatePayload, channels);
  return {
    fileCount: paths.PAYLOAD.length,
    remote: transport => new SportRemote(transport),
    loadPayload,
    validatePayload,
    ...((channels || units || paths.CHOICES.length) && {
      settingsFields: [...channels?.settingsFields ?? [], ...paths.CHOICES.map(choice => choice.FIELD), ...(units ? [FIELD] : [])],
    }),
    ...(channels && { fromProfile: channels.fromProfile, manualChoices: false }),
    install: (nbt, providers, files, log, progress, settings) => nbt.install(providers, files, log, progress, settings),
    check,
    ...sportStatus(paths, channels, units),
  };
}

module.exports = { sportDescriptor, sportStatus, stageBuild, stageSport };
