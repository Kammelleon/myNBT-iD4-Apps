// SPDX-License-Identifier: GPL-3.0-only
// stage and select a complete phone package slot
const { posix } = require('node:path');
const { InstallError } = require('#nbt/errors');
const { RT, PLUGIN, SLOT_FILE, SLOT_LOADED, SLOT_LINK, LOCK, MARK, RECORDS, MAIN, quote } = require('./paths');
const { ascii, split, slotState, packageStatus } = require('./status');
const { preflight, prepare, refuseOldPackage } = require('./preflight');
const { filesMatch, listing, writeFiles, installPluginFolder } = require('./files');

function forSlot(files, slotDir) {
  const plugin = [];
  const rest = [];
  for (const entry of files) {
    const path = entry.target.replaceAll('{slot}', slotDir);
    (path.startsWith(PLUGIN + '/') ? plugin : rest).push({ ...entry, path });
  }
  return { plugin, rest };
}

async function finishSlot(nbt, log, slotDir, keep, version) {
  const reserved = new Set([...keep, LOCK, 'version', ...RECORDS]);
  for (const name of await listing(nbt, slotDir)) {
    if (reserved.has(name)) continue;
    log(`  remove ${name} (not in this package)`);
    await nbt.run('rm -rf ' + quote(slotDir + '/' + name), { check: false });
  }
  await nbt.put(Buffer.from(version + '\n'), slotDir + '/version', '644');
  await nbt.run('rm -f ' + RECORDS.map(name => quote(slotDir + '/' + name)).join(' '));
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

async function runningSlot(nbt, state, existing) {
  const record = await nbt.read(`cat '${SLOT_LOADED}'`);
  if (record.code === 0) {
    const loaded = /^([ab])(?:\s+\d+-\d+)?$/.exec(ascii(record.stdout).trim())?.[1];
    if (loaded && (!state.running || loaded === state.running)) return loaded;
  } else if ((await nbt.read(`test ! -e '${SLOT_LOADED}'`)).code === 0) {
    if (state.running || state.idle || state.disabled || !existing) return state.running;
    // an older package without slots, or a first install that stopped before any slot: no slot can be running
    const slots = `test -d '${RT}/slot-a' -o -d '${RT}/slot-b'`;
    if ((await nbt.read(slots)).code === 1) return null;
  }
  throw new InstallError('Cannot identify the running phone slot. Restart the NBT and reconnect.');
}

async function reserve(nbt, slotDir, existing, target) {
  const lock = quote(slotDir + '/' + LOCK);
  const fresh = (await nbt.read('test ! -e ' + lock)).code === 0;
  await nbt.run(`mkdir -p '${slotDir}' && touch ${lock}`);
  try {
    const running = await runningSlot(nbt, await slotState(nbt), existing);
    if (target === running) throw new InstallError('The target phone slot is running. Try again.');
  } catch (error) {
    if (fresh) await nbt.run('rm -f ' + lock);
    throw error;
  }
  await nbt.run(`touch '${slotDir}/${MARK}'`);
}

async function install(nbt, version, files, log = console.log, progress = () => {}, { force = false, slot } = {}) {
  if (slot !== undefined && slot !== 'a' && slot !== 'b') throw new InstallError('Invalid slot: ' + slot);
  log(`Package ${version}, ${files.length} files`);
  progress('framework');
  await refuseOldPackage(nbt);
  await preflight(nbt, log);
  const absent = `test ! -e '${PLUGIN}' && test ! -e '${RT}'`;
  const existing = (await nbt.read(absent)).code !== 0;
  const state = await slotState(nbt);
  const { selected } = state;
  const running = await runningSlot(nbt, state, existing);
  const target = slot ?? (running === 'a' ? 'b' : running === 'b' ? 'a' : selected);
  if (target === running) throw new InstallError('Cannot install into the running phone slot.');
  await prepare(nbt);
  await nbt.run(`chmod 700 '${RT}'`);
  log(`Installing into slot ${target.toUpperCase()} (running now: ${running?.toUpperCase() ?? 'none'})`);
  const slotDir = `${RT}/slot-${target}`;
  const { plugin, rest } = forSlot(files, slotDir);
  const keep = new Set(rest.filter(entry => entry.path.startsWith(slotDir + '/'))
    .map(entry => posix.basename(entry.path)));
  let processed = 0;
  const onFile = () => progress('copy', ++processed);
  progress('copy', 0);
  await reserve(nbt, slotDir, existing, target);
  for (const directory of [...new Set(rest.map(entry => posix.dirname(entry.path)))].sort()) {
    await nbt.run('mkdir -p ' + quote(directory));
  }
  // the loader starts any slot that has the main library, even one an install left half written: it goes first and
  // comes back last
  const main = slotDir + '/' + MAIN;
  await nbt.run('rm -f ' + quote(main));
  const skipped = await writeFiles(nbt, log, rest.filter(entry => entry.path !== main), force, onFile);
  log(`  ${skipped} of ${rest.length} files unchanged, not written again`);
  await finishSlot(nbt, log, slotDir, keep, version);
  await writeFiles(nbt, log, rest.filter(entry => entry.path === main), true, onFile);
  await installPluginFolder(nbt, log, plugin, force, onFile);
  if (!await filesMatch(nbt, plugin)) throw new InstallError('Phone loader verification failed.');
  await nbt.put(Buffer.from(target + '\n'), SLOT_FILE, '644');
  await nbt.run(`rm -f '${slotDir}/${LOCK}'`);
  log(`Slot ${target.toUpperCase()} is complete and is used from the next start on.`);
  progress('guard');
  await finishInstall(nbt, log, slotDir, keep);
  progress('restart');
  return packageStatus(true, running, target, String(version));
}

module.exports = { install };
