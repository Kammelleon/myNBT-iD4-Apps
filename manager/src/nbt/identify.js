// SPDX-License-Identifier: GPL-3.0-only
// names the control units: a one-shot reader in RAM reads F150 of each one, the diagnostic group table names the index
const fs = require('node:fs/promises');
const { InstallError } = require('./errors');
const { put } = require('./put');
const TABLE = require('../../../platform/ecu-identify/variants.json');

const REMOTE = '/fs/ram3/ecu-identify';
// an SSH command does not inherit the boot environment, and the MOST library and its dependencies live in /opt/sys/lib
const LIBRARIES = 'LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib ';
// the channel order of platform/ecu-identify/files.cpp
const UNITS = ['12', '18', '19', '29', '1C'];
// a manual gearbox: the status of a car without this control unit, and the choice for it among the gearbox tables
const [GEARBOX, MANUAL] = ['18', 'manual'];
const EMPTY = Buffer.alloc(0);
// only a timeout or a missing downstream reply allows a fresh reader to continue after a failure
const LOCKED = 7;
const SILENT = 8;
const SUBNET_NO_RESPONSE = 10;
const DETAIL_LINES = 60;
const identified = new WeakMap();

function detectedTables(session) {
  return identified.get(session);
}

// "S3 <refused> <time> <raw> ..." with one pair per channel
function parseRecord(text, channel) {
  const parts = text.trim().split(/\s+/);
  if (parts[0] !== 'S3' || parts.length !== 2 + 2 * UNITS.length || !parts.every((p, i) => !i || /^\d+$/.test(p))) {
    return null;
  }
  if (Number(parts[1]) & (1 << channel)) return { refused: true };
  if (parts[2 + 2 * channel] === '0') return null;
  // the index is the reply's first three bytes, as the fault reader takes it; a longer reply keeps them in front
  let value = Number(parts[3 + 2 * channel]);
  while (value > 0xFFFFFF) value = Math.floor(value / 256);
  return { index: value.toString(16).toUpperCase().padStart(6, '0') };
}

function describe(ecu, reading) {
  const unit = { ecu, unit: TABLE.units[ecu] };
  if (reading?.refused) return { ...unit, status: 'refused' };
  if (!reading?.index) return { ...unit, status: 'none' };
  const variant = TABLE.variants.find(entry => entry.ecu === ecu && entry.index === reading.index);
  if (!variant) return { ...unit, status: 'unknown', index: reading.index };
  return { ...unit, status: 'known', index: reading.index, table: variant.table, name: variant.name,
    ...(variant.engine ? { engine: variant.engine } : {}) };
}

function summary(unit) {
  if (unit.status === 'none') return unit.unit + ': no answer';
  if (unit.status === MANUAL) return unit.unit + ': manual, no control unit answers';
  if (unit.status === 'refused') return unit.unit + ': answered with a refusal to the F150 read';
  if (unit.status === 'skipped') return unit.unit + ': not read';
  if (unit.status === 'unknown') return unit.unit + ': unlisted index ' + unit.index + ' (known by address only)';
  return unit.unit + ': ' + unit.name + (unit.engine ? ' (' + unit.engine + ')' : '') + ', index ' + unit.index;
}

// one line that adds up to all five units; a manual gearbox counts as no answer
function tally(units) {
  const count = status => units.filter(unit => unit.status === status).length;
  return 'Detection finished: known ' + count('known') + ', unknown ' + count('unknown') + ', refused ' +
    count('refused') + ', no answer ' + (count('none') + count(MANUAL)) + ', not read ' + count('skipped') + '.';
}

// why the reader's answer for one unit stops the scan, or nothing when the scan goes on
function stopReason(code, reading) {
  if (code === LOCKED) return 'A gauge page is reading the car right now. Close it in iDrive and try again.';
  if (code === 0 && !reading) return 'The control unit reader gave an unreadable answer.';
  if (code !== 0 && code !== SILENT && code !== SUBNET_NO_RESPONSE) {
    return 'The car\'s diagnostic link did not answer clearly (exit ' + code + '). Detection stopped.';
  }
  return null;
}

// one fresh reader for one unit
async function readUnit(run, channel, log) {
  const ecu = UNITS[channel];
  log('Detection ' + (channel + 1) + ' of ' + UNITS.length + ': asking ' + TABLE.units[ecu] + ' (' + ecu + ') for F150.');
  const { code, stdout, stderr } = await run(LIBRARIES + REMOTE + ' --once ' + (1 << channel), { check: false, maxOutput: 4096 });
  // every line the reader wrote, so a failed library load or MOST start shows in the log
  const details = stderr.toString('latin1').trim().split('\n').filter(Boolean).slice(0, DETAIL_LINES);
  for (const detail of details) log('nbt_identify ' + ecu + ': ' + detail.trimEnd());
  const reading = code === 0 ? parseRecord(stdout.toString('latin1'), channel) : null;
  return { stopped: stopReason(code, reading), unit: describe(ecu, reading) };
}

// a unit can miss one question while the others answer, so the silent ones are asked once more
async function askSilentAgain(run, units, log) {
  if (units.every(unit => unit.status === 'none')) return;
  for (const [channel, { status }] of units.entries()) {
    if (status !== 'none') continue;
    const { stopped, unit } = await readUnit(run, channel, log);
    if (stopped) return log(stopped);
    log(summary(unit) + ' (asked twice)');
    units[channel] = unit;
  }
}

// every automatic has a gearbox control unit: silent three times while the engine and DSC answer means a manual
async function nameManual(run, units, log) {
  const [engine, gearbox, , dsc] = units;
  if (gearbox.status !== 'none' || engine.status === 'none' || dsc.status === 'none') return;
  const { stopped, unit } = await readUnit(run, UNITS.indexOf(GEARBOX), log);
  if (stopped) return log(stopped);
  units[1] = unit.status === 'none' ? { ...unit, status: MANUAL } : unit;
  log(summary(units[1]) + ' (asked three times)');
}

// the units read before a stop stay in the list; the ones after it are marked as not read
async function scan(run, log) {
  const units = [];
  for (const [channel] of UNITS.entries()) {
    const { stopped, unit } = await readUnit(run, channel, log);
    if (stopped) {
      log(stopped);
      for (const rest of UNITS.slice(channel)) units.push({ ecu: rest, unit: TABLE.units[rest], status: 'skipped' });
      log(tally(units));
      return { units, stopped };
    }
    log(summary(unit));
    units.push(unit);
  }
  await askSilentAgain(run, units, log);
  await nameManual(run, units, log);
  log(tally(units));
  return { units };
}

async function identify(session, binary, log) {
  identified.delete(session);
  const run = (command, options = {}) => session.execute(command, { stdin: EMPTY, timeout: 30, check: true, ...options });
  const data = await fs.readFile(binary);
  try {
    await put(run, data, REMOTE, '755');
    const result = await scan(run, log);
    const known = result.units.filter(unit => unit.status === 'known');
    identified.set(session, Object.fromEntries(known.map(unit => [unit.ecu, unit.table])));
    return result;
  } finally {
    try {
      const { code } = await run("rm -f '" + REMOTE + "' '" + REMOTE + ".tmp'", { check: false });
      if (code !== 0) log('Could not remove ' + REMOTE + ' (exit ' + code + ').');
    } catch {
      log('Could not confirm the removal of ' + REMOTE + '. Restarting the head unit clears it.');
    }
  }
}

module.exports = { GEARBOX, MANUAL, UNITS, describe, detectedTables, identify, parseRecord, summary };
