// SPDX-License-Identifier: GPL-3.0-only
// a pretend SSH-over-ENET check, open and close for the demo, so the connection screen can be
// clicked through without a car. The scenario is chosen from the Demo menu (settings.ssh); nothing is ever
// sent. The clean scenario writes a real original-state record, so Close runs through the Manager's own code.
const fs = require('node:fs/promises');
const { InstallError } = require('#nbt/errors');
const { SCHEMA, statePath, saveState, loadState } = require('#nbt/enet/state');
const { settings, wait } = require('./state');

const HU_IP = '169.254.199.99';
const VIN = 'WBAXX1234567890AB';
const IDENTITY = ['HWEL'];
const BANNER = 'SSH-2.0-dropbear_2012.55';

let open = false;   // whether the clean-scenario demo unit currently has SSH open

// write the original-state record the Manager saves before an open, so Check and Close find it on disk;
// returns the record's path
async function saveOriginal(stateDir, phase) {
  const path = statePath(stateDir);
  const stamp = new Date().toISOString();
  await saveState(path, { schema: SCHEMA, created_utc: stamp, vin: VIN, identity: IDENTITY, gateway: HU_IP,
    hu_ip: HU_IP, debug_initial: 0, ssh_tcp_initial: 'refused', phase, opened_utc: stamp }, { create: true });
  return path;
}

async function sshState({ log } = {}) {
  await wait(700);
  log?.('[demo] read the SSH state over ENET; nothing was sent');
  // no-gateway: no unit answered, so the unified search falls back to the TCP scan. ambiguous: two gateways, which
  // the search surfaces instead of scanning blindly.
  if (settings.ssh === 'no-gateway') {
    throw new InstallError('No ENET gateway (DIAGADR 10) answered. Cable connected and ignition on? (demo)');
  }
  if (settings.ssh === 'ambiguous') {
    throw new InstallError('More than one ENET gateway answered (169.254.1.1, 169.254.2.1). ' +
      'Connect only the intended vehicle or select its adapter. (demo)');
  }
  if (settings.ssh === 'unclear') return { huIp: HU_IP, vin: VIN, debug: 0, port: 'unknown', identity: IDENTITY };
  // already-open stays closed here, so Open is offered and can report the race
  const live = settings.ssh === 'unlocked' || settings.ssh !== 'already-open' && open;
  return { huIp: HU_IP, vin: VIN, debug: live ? 1 : 0, port: live ? 'open' : 'refused', identity: IDENTITY };
}

async function unlockSsh({ log, stateDir } = {}) {
  await wait(1200);
  if (settings.ssh === 'already-open') {
    log?.('[demo] the unit was already open; nothing was changed');
    return { huIp: HU_IP, identity: IDENTITY, alreadyOpen: true, banner: BANNER };
  }
  if (settings.ssh === 'open-fails') {
    await saveOriginal(stateDir, 'opening');   // the record is saved before the attempt, as on a real open
    open = true;                               // the sequence may have reached the enable routine
    const failure = new InstallError('The open sequence failed after it began, so SSH may now be open on ' +
      HU_IP + '. Run Check SSH, then Close SSH to close the unit if needed. Routine FDAC did not confirm (demo).');
    failure.recovery = { huIp: HU_IP, vin: VIN, identity: IDENTITY };
    throw failure;
  }
  const path = await saveOriginal(stateDir, 'opened');
  open = true;
  log?.('[demo] opened SSH over ENET and saved the original state');
  return { huIp: HU_IP, vin: VIN, identity: IDENTITY, banner: BANNER, statePath: path };
}

async function restoreSsh({ log, statePath: path } = {}) {
  await wait(900);
  const record = await loadState(path);
  if (settings.ssh === 'close-fails') {
    await saveState(path, { ...record, phase: 'closing' });
    throw new InstallError('The close attempt could not be verified, so SSH may still be open on ' + HU_IP + ' (demo).');
  }
  await saveState(path, { ...record, phase: 'closed', closed_utc: new Date().toISOString() });
  open = false;
  log?.('[demo] closed SSH and restored the saved original state');
  return { huIp: HU_IP, vin: VIN, port: 'refused', identity: IDENTITY };
}

// close a unit opened by another tool: there is no record, so this only forces the locked state and writes nothing
async function forceCloseSsh({ log } = {}) {
  await wait(900);
  if (settings.ssh === 'force-close-fails') {
    throw new InstallError('The forced close could not be confirmed, so SSH may still be open on ' + HU_IP +
      ' (VIN ' + VIN + '). Run Check SSH before trusting it (demo).');
  }
  open = false;
  log?.('[demo] forced SSH off to the standard locked state; no record was written');
  return { huIp: HU_IP, vin: VIN, identity: IDENTITY, port: 'refused' };
}

// a fresh scenario starts without records from an earlier click-through; one already opened by the Manager has its own
async function resetSsh(stateDir) {
  await fs.rm(stateDir, { recursive: true, force: true });
  open = ['opened', 'close-fails'].includes(settings.ssh);
  if (!open) return;
  await fs.mkdir(stateDir, { recursive: true });
  await saveOriginal(stateDir, 'opened');
}

module.exports = { sshState, unlockSsh, restoreSsh, forceCloseSsh, resetSsh };
