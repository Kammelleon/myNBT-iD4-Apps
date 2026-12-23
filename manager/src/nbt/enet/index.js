// SPDX-License-Identifier: GPL-3.0-only
// Open or close the head unit's SSH service over ENET, end to end: find the gateway, run the UDS
// sequence, and prove the result on the real port 22. Never report success on any failed step.
// Opening is guarded like the reference tool: a unit that already answers on 22 is left untouched, a
// unit whose state is not a clean debug-off/refused is not changed, and the original state is written
// to a durable record before anything is opened so the close can be bound to this exact vehicle.
const { InstallError } = require('../errors');
const { connect } = require('./transport');
const { discoverGateway, adapters } = require('./discovery');
const { identify, readHuIp, readVin, readDebugState, openSsh, closeSsh, label } = require('./unlock');
const { tcpState, probeSsh, waitForSsh } = require('./probe');
const { SCHEMA, statePath, saveState, loadState, validRecord } = require('./state');

// the default transport binds to the adapter that reached the gateway; options.socketConnect lets a test
// drive the low-level socket while still exercising this real handoff
const transportFor = options => options.connectTransport ||
  ((ip, link) => connect(ip, { localAddress: link, connect: options.socketConnect }));

// logging must never break an open or close, nor escape an event handler: a throw from the caller's log is swallowed
const safeLog = fn => (typeof fn === 'function' ? line => { try { fn(line); } catch { /* logging is best-effort */ } } : () => {});

// every IPv4 address on this PC: the port-22 probe binds to a local adapter, so a unit IP matching any of them
// would check the PC itself, never the vehicle. Injectable so a test is not tied to the real machine's addresses.
const pcAddresses = options => options.localAddresses || adapters().map(a => a.address);

// resolve the gateway and the adapter that reached it, connect on that adapter, and hand both to the body,
// so the diagnostic channel and the independent port-22 check always share one local link
async function withGateway({ gatewayIp, localAddress, log, discover, connectTransport }, use) {
  let ip = gatewayIp;
  let link = localAddress;
  if (!ip) {
    log('Looking for the ENET gateway...');
    const result = await discover({ localAddress, log });
    if (result.ambiguous) {
      throw new InstallError('More than one ENET gateway answered (' + result.ambiguous.join(', ') +
        '). Connect only the intended vehicle or select its adapter.');
    }
    if (!result.ip) {
      const detail = result.reached ? 'Cable connected and ignition on?'
        : 'No adapter could broadcast' + (result.errors && result.errors.length ? ' (' + result.errors.join('; ') + ')' : '') + '.';
      throw new InstallError('No ENET gateway (DIAGADR 10) answered. ' + detail);
    }
    ip = result.ip;
    link = result.localAddress || localAddress;
    log('Gateway found at ' + ip + (link ? ' via ' + link : '') + '.');
  }
  const client = await connectTransport(ip, link);
  try {
    return await use(client, { ip, link });
  } finally {
    client.close();
  }
}

// read what the unit is and whether SSH is already up, changing nothing
async function sshState(options) {
  const log = safeLog(options.log);
  const checkPort = options.tcpState || tcpState;
  return withGateway({ ...options, log, discover: options.discover || discoverGateway,
    connectTransport: transportFor(options) }, async (client, { ip, link }) => {
    const identity = await identify(client);
    const huIp = await readHuIp(client, pcAddresses(options));
    const vin = await readVin(client);
    const debug = await readDebugState(client);
    const port = await checkPort(huIp, { localAddress: link });
    // gateway and link stay in the main process: they bind a later force-close to this exact check, never shown
    return { huIp, vin, debug, port, identity: identity.map(label), gateway: ip, link };
  });
}

// open SSH, then verify a real SSH banner answers on the head-unit IP
async function unlockSsh(options) {
  const { now = () => new Date() } = options;
  const log = safeLog(options.log);
  const checkPort = options.tcpState || tcpState;
  const probe = options.probe || probeSsh;
  const verify = options.verify || waitForSsh;
  const persist = options.saveState || saveState;
  const recordPath = () => {
    if (options.statePath) return options.statePath;
    if (options.stateDir) return statePath(options.stateDir, now);
    throw new InstallError('A state directory is required to open SSH so the original state can be restored.');
  };

  const outcome = await withGateway({ ...options, log, discover: options.discover || discoverGateway,
    connectTransport: transportFor(options) }, async (client, { ip, link }) => {
    const identity = await identify(client);
    const labels = identity.map(label);
    const huIp = await readHuIp(client, pcAddresses(options));
    // a unit that already serves SSH is left untouched: no security routines are sent to an open unit.
    // an open port that is not SSH is not "already open" and is not unlocked either: it is reported, not changed.
    const port = await checkPort(huIp, { localAddress: link });
    if (port === 'open') {
      let banner;
      try {
        banner = await probe(huIp, { localAddress: link });
      } catch (error) {
        throw new InstallError('Port 22 on ' + huIp + ' accepts connections but did not present an SSH banner; ' +
          'this unit was not changed. ' + error.message);
      }
      log('SSH already answers on ' + huIp + '; no unlock commands were sent.');
      return { huIp, identity: labels, alreadyOpen: true, banner };
    }
    const vin = await readVin(client);
    const debug = await readDebugState(client);
    // never change a pre-existing or unknown state: require a clean debug-off unit with port 22 refused
    if (debug !== 0x00 || port !== 'refused') {
      throw new InstallError('Opening blocked: the unit must start from debug off (00) and port 22 explicitly ' +
        'refused; a pre-existing or unknown state is not changed (debug=' + debug.toString(16) + ', port=' + port + ').');
    }
    const path = recordPath();
    const record = { schema: SCHEMA, created_utc: now().toISOString(), vin, identity: labels, gateway: ip,
      hu_ip: huIp, debug_initial: 0, ssh_tcp_initial: 'refused', phase: 'opening' };
    await persist(path, record, { create: true });   // written before opening; refuses to overwrite
    log('Original state saved before opening: ' + path);
    // once the record is saved and opening has begun, any failure carries the recovery details to close later
    try {
      await openSsh(client, identity, log);
    } catch (error) {
      // the sequence may have reached the enable routine before failing, so SSH might now be on. Say so and
      // point to the Check then Close controls, the same honest stance as a failed banner check; the record is saved
      const failure = new InstallError('The open sequence failed after it began, so SSH may now be open on ' +
        huIp + '. Run Check SSH, then Close SSH to close the unit if needed. ' + error.message);
      failure.recovery = { huIp, vin, identity: labels, statePath: path };
      throw failure;
    }
    return { huIp, vin, identity: labels, alreadyOpen: false, link, path, record };
  });

  if (outcome.alreadyOpen) {
    return { huIp: outcome.huIp, identity: outcome.identity, alreadyOpen: true, banner: outcome.banner };
  }
  log('UDS reported the service open; verifying port 22...');
  let banner;
  try {
    banner = await verify(outcome.huIp, { localAddress: outcome.link });
  } catch (error) {
    const failure = new InstallError('The unit accepted the open sequence but SSH was not confirmed on ' +
      outcome.huIp + '; it may still be coming up. ' + error.message);
    failure.recovery = { huIp: outcome.huIp, vin: outcome.vin, identity: outcome.identity, statePath: outcome.path };
    throw failure;
  }
  // a failure to record the verified-open phase must not undo a real open
  try { await persist(outcome.path, { ...outcome.record, phase: 'opened', opened_utc: now().toISOString() }); }
  catch (error) { log('Warning: SSH is open but the saved state could not be updated: ' + error.message); }
  log('SSH is up: ' + banner);
  return { huIp: outcome.huIp, vin: outcome.vin, identity: outcome.identity, banner, statePath: outcome.path };
}

// restore the service to off and verify debug=0 with a refused port 22; only acts if it is on. A close is
// bound to the durable original-state record loaded from options.statePath, the authoritative on-disk state,
// so it can act only on the exact vehicle that this application opened, from a state it itself saved.
async function restoreSsh(options) {
  const { now = () => new Date() } = options;
  const log = safeLog(options.log);
  const checkPort = options.tcpState || tcpState;
  const persist = options.saveState || saveState;
  const load = options.loadState || loadState;
  // a restore must be able to both read and record the durable state, so the state file path is required and
  // the record is always loaded from that file: the authoritative on-disk state, never a caller-supplied copy
  if (!options.statePath) {
    throw new InstallError('Restoring SSH needs the saved original-state record file of the unit that was opened.');
  }
  const record = await load(options.statePath);
  if (!validRecord(record)) throw new InstallError('The original-state record is not eligible for a restore.');
  const savePhase = extra => persist(options.statePath, { ...record, ...extra });

  let reached = false;   // true once the unit answers identification, to tell a failed close apart from no contact
  let result;
  try {
    result = await withGateway({ ...options, log, discover: options.discover || discoverGateway,
      connectTransport: transportFor(options) }, async (client, { link }) => {
      const identity = await identify(client);
      const vin = await readVin(client);
      const labels = identity.map(label);
      const sameIdentity = record.identity.length === labels.length &&
        record.identity.every((item, i) => item === labels[i]);
      if (record.vin !== vin || !sameIdentity) {
        throw new InstallError('The connected head unit does not match the one that was opened.');
      }
      reached = true;   // the recorded vehicle itself answered: only now is "reached" true, not just any unit
      const huIp = await readHuIp(client, pcAddresses(options));
      if (record.hu_ip !== huIp) {
        throw new InstallError('The head-unit address changed from the saved record; no close was sent.');
      }
      const current = await readDebugState(client);
      if (current === 0xff) throw new InstallError('The head unit reports an undefined debug state; no close was sent.');
      if (record.phase === 'closed' && current !== 0x00) {
        throw new InstallError('This record was already restored; a later activation is not owned by this operation.');
      }
      let changed = false;
      try {
        if (current === 0x01) {
          await savePhase({ phase: 'closing' });
          log('Closing the SSH service...');
          changed = true;
          await closeSsh(client);
        }
        if (await readDebugState(client) !== 0x00) throw new InstallError('The head unit did not report SSH as closed.');
        // only an explicit refusal confirms closure; an unknown state (timeout, routing) is never success
        const port = await checkPort(huIp, { localAddress: link });
        if (port !== 'refused') {
          throw new InstallError(port === 'open'
            ? 'Port 22 still accepts connections after closing; SSH is not confirmed closed.'
            : 'Could not confirm port 22 is refused (state: ' + port + ').');
        }
        // the same live unit must still be there, so the verified "closed" belongs to this unit
        if (await readVin(client) !== vin || (await identify(client)).map(label).join('|') !== labels.join('|')) {
          throw new InstallError('The head unit changed during the close; the result is not trusted.');
        }
        log('SSH is closed (port 22 refused).');
        return { huIp, vin, port, identity: labels };
      } catch (error) {
        // a close was sent this run, or a previous run left it mid-close: the unit may still be open
        if (changed || record.phase === 'closing') {
          throw new InstallError('The close attempt could not be verified, so SSH may still be ' +
            'open on ' + huIp + ' (VIN ' + vin + '). Check again before trusting it. ' + error.message);
        }
        throw error;
      }
    });
  } catch (error) {
    // a record left mid-close means SSH may still be open; keep that warning across the whole recovery. A unit
    // that answered but could not confirm the close is reported apart from one that was never reached at all.
    if (record.phase === 'closing' && !/may still be open/i.test(error.message)) {
      throw new InstallError('A previous close of this unit was never confirmed, so SSH may still be open; ' +
        (reached ? 'the unit was reached but the close could not be confirmed. '
                 : 'the unit could not be reached to check again. ') + error.message);
    }
    throw error;
  }

  // closure is verified above. A record that already reads closed needs no write at all, so a repeat restore
  // neither rewrites a complete (possibly read-only) file nor fails on a transient read of it. Otherwise the
  // terminal phase is recorded idempotently (advanceOnly), so an overlapping restore cannot overwrite the
  // first close time; a real write failure is surfaced, not reported as a failed close and not passed over.
  if (record.phase !== 'closed') {
    try {
      await persist(options.statePath, { ...record, phase: 'closed', closed_utc: record.closed_utc || now().toISOString() },
        { advanceOnly: true });
    } catch (error) {
      throw new InstallError('SSH is closed and verified on this unit, but the state record could not be ' +
        'updated, so it still reads an unfinished state. The close is complete; fix the PC-side record. ' +
        error.message);
    }
  }
  return result;
}

// close SSH on a unit this application did not open: there is no saved original state, so this forces only the
// standard locked state (debug off, port 22 refused) and never reads or writes a record. The caller passes the
// exact unit it checked (expected); this re-verifies the gateway, the local link and the unit before acting and
// confirms the result afterwards, the same proof restoreSsh uses for a record-bound close.
async function forceCloseSsh(options) {
  const log = safeLog(options.log);
  const checkPort = options.tcpState || tcpState;
  const probe = options.probe || probeSsh;
  const expected = options.expected || {};
  return withGateway({ ...options, log, discover: options.discover || discoverGateway,
    connectTransport: transportFor(options) }, async (client, { ip, link }) => {
    // the rediscovered gateway and local link must be the ones the check used, so a cable swap to another
    // vehicle between the check and here cannot redirect the close
    if (expected.gateway && ip !== expected.gateway) {
      throw new InstallError('The ENET gateway changed since the check; no close was sent.');
    }
    if (expected.link && link !== expected.link) {
      throw new InstallError('The network adapter changed since the check; no close was sent.');
    }
    const identity = (await identify(client)).map(label);
    const vin = await readVin(client);
    const huIp = await readHuIp(client, pcAddresses(options));
    const sameUnit = Array.isArray(expected.identity) && expected.identity.length === identity.length &&
      expected.identity.every((item, i) => item === identity[i]);
    if (vin !== expected.vin || huIp !== expected.huIp || !sameUnit) {
      throw new InstallError('The connected head unit does not match the one that was checked; no close was sent.');
    }
    const debug = await readDebugState(client);
    if (debug === 0xff) throw new InstallError('The head unit reports an undefined debug state; no close was sent.');
    const port = await checkPort(huIp, { localAddress: link });
    if (debug === 0x00 && port === 'refused') {
      log('SSH is already closed on ' + huIp + ' (debug off, port 22 refused); nothing was sent.');
      return { huIp, vin, identity, port, alreadyClosed: true };
    }
    // only a clean open unit is closed: debug on and a real SSH banner, not a bare open port in an unknown state
    if (debug !== 0x01 || port !== 'open') {
      throw new InstallError('The unit is not in a clean open state (debug=' + debug.toString(16) +
        ', port=' + port + '); no close was sent.');
    }
    try {
      await probe(huIp, { localAddress: link });
    } catch (error) {
      throw new InstallError('Port 22 on ' + huIp + ' accepts connections but did not present an SSH banner; ' +
        'this unit was not changed. ' + error.message);
    }
    log('Forcing the SSH service off...');
    try {
      await closeSsh(client);
      if (await readDebugState(client) !== 0x00) throw new InstallError('The head unit did not report SSH as closed.');
      const after = await checkPort(huIp, { localAddress: link });
      if (after !== 'refused') {
        throw new InstallError(after === 'open'
          ? 'Port 22 still accepts connections after closing; SSH is not confirmed closed.'
          : 'Could not confirm port 22 is refused (state: ' + after + ').');
      }
      // the same live unit must still be there, re-reading its address too, so a refusal at an old address cannot count
      if (await readVin(client) !== vin || (await identify(client)).map(label).join('|') !== identity.join('|') ||
          await readHuIp(client, pcAddresses(options)) !== huIp) {
        throw new InstallError('The head unit changed during the close; the result is not trusted.');
      }
      log('SSH is closed (port 22 refused).');
      return { huIp, vin, identity, port: after };
    } catch (error) {
      // a close command was sent this run, so the unit may be open; stay honest and point to Check SSH
      throw new InstallError('The forced close could not be confirmed, so SSH may still be open on ' + huIp +
        ' (VIN ' + vin + '). Run Check SSH before trusting it. ' + error.message);
    }
  });
}

module.exports = { sshState, unlockSsh, restoreSsh, forceCloseSsh };
