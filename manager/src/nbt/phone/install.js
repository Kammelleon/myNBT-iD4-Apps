// SPDX-License-Identifier: GPL-3.0-only
// stage and select a complete phone package slot
const { posix } = require('node:path');
const { InstallError } = require('#nbt/errors');
const { RT, PLUGIN, SLOT_FILE, SLOT_LINK, LOCK, MARK, RECORDS, quote } = require('./paths');
const { ascii, split, slotState, packageStatus } = require('./status');
const { preflight, refuseOldPackage } = require('./preflight');
const { listing, writeFiles, installPluginFolder } = require('./files');

const { checkOption, stageMirror } = require('./mirror');

function forSlot(files, slotDir) {
  const plugin = [];
  const rest = [];
  for (const entry of files) {
    const path = entry.target.replaceAll('{slot}', slotDir);
    (path.startsWith(PLUGIN + '/') ? plugin : rest).push({ ...entry, path });
  }
  return { plugin, rest };
}

async function finishSlot(nbt, log, slotDir, keep, version, target) {
  const reserved = new Set([...keep, LOCK, 'version', ...RECORDS]);
  for (const name of await listing(nbt, slotDir)) {
    if (reserved.has(name)) continue;
    log(`  remove ${name} (not in this package)`);
    await nbt.run('rm -rf ' + quote(slotDir + '/' + name), { check: false });
  }
  await nbt.put(Buffer.from(version + '\n'), slotDir + '/version', '644');
  await nbt.run('rm -f ' + RECORDS.map(name => quote(slotDir + '/' + name)).join(' '));
  await nbt.run(`rm -f '${slotDir}/${LOCK}'`);
  await nbt.put(Buffer.from(target + '\n'), SLOT_FILE, '644');
  log(`Slot ${target.toUpperCase()} is complete and is used from the next start on.`);
}

async function finishInstall(nbt, log, slotDir, keep) {
  const moved = [...new Set([...keep, 'VERSION'])].sort().map(quote).join(' ');
  await nbt.run(`cd '${RT}' && rm -f ${moved}`, { check: false });
  if ((await slotState(nbt)).running) {
    await nbt.run(`test -s '${SLOT_LINK}/${MARK}' || rm -f '${SLOT_LINK}/${MARK}'`, { check: false });
  }
  const dpi = quote(RT + '/vid.dpi');
  await nbt.run(`test -f ${dpi} || echo 100 > ${dpi}`);
  await nbt.run(`rm -f '${RT}/disabled'`);
  const { stdout } = await nbt.read(`cat '${RT}/boot.guard'`);
  const guard = split(ascii(stdout));
  if (guard.length === 2 && /^\d+$/.test(guard[1]) && Number(guard[1]) > 0) {
    log(`NOTE: the restart guard had switched the automatic start off (${guard.join(' ')}). ` +
      'The head unit had restarted several times shortly after the service started. The guard is reset now. ' +
      'If it happens again: unplug the phone and report the diagnostic logs.');
  }
  await nbt.run(`rm -f '${RT}/boot.guard'`);
  await nbt.run(`rm -f '${RT}/gateway'`, { check: false });
  const result = await nbt.read(`ls -l '${RT}' '${slotDir}' '${PLUGIN}'`);
  log(result.stdout.toString().trimEnd());
  log('Done. Restart iDrive, then hold BACK to open CarPlay / Android Auto.');
}

async function install(nbt, version, files, log = console.log, progress = () => {}, { force = false, slot, mirror } = {}) {
  checkOption(mirror);
  if (slot !== undefined && slot !== 'a' && slot !== 'b') throw new InstallError('Invalid slot: ' + slot);
  log(`Package ${version}, ${files.length} files`);
  progress('framework');
  await refuseOldPackage(nbt);
  await preflight(nbt, log);
  await nbt.run(`chmod 700 '${RT}'`);
  const { running, selected } = await slotState(nbt);
  const target = slot ?? (running === 'a' ? 'b' : running === 'b' ? 'a' : selected);
  log(`Installing into slot ${target.toUpperCase()} (running now: ${running?.toUpperCase() ?? 'none'})`);
  const slotDir = `${RT}/slot-${target}`;
  const { plugin, rest } = forSlot(files, slotDir);
  const keep = new Set(rest.filter(entry => entry.path.startsWith(slotDir + '/'))
    .map(entry => posix.basename(entry.path)));
  let processed = 0;
  const onFile = () => progress('copy', ++processed);
  progress('copy', 0);
  await nbt.run(`mkdir -p '${slotDir}' && touch '${slotDir}/${LOCK}' '${slotDir}/${MARK}'`);
  for (const directory of [...new Set(rest.map(entry => posix.dirname(entry.path)))].sort()) {
    await nbt.run('mkdir -p ' + quote(directory));
  }
  const skipped = await writeFiles(nbt, log, rest, force, onFile);
  log(`  ${skipped} of ${rest.length} files unchanged, not written again`);
  const enabled = await stageMirror(nbt, mirror, selected, target, keep);
  await finishSlot(nbt, log, slotDir, keep, version, target);
  await installPluginFolder(nbt, log, plugin, force, onFile);
  progress('guard');
  await finishInstall(nbt, log, slotDir, keep);
  progress('restart');
  const result = packageStatus(true, running, target, String(version));
  return enabled === undefined ? result : { ...result, mirror: enabled };
}

module.exports = { install };
