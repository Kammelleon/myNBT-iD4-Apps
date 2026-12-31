// SPDX-License-Identifier: GPL-3.0-only
// restart the head unit the way the phone package's installer does: nbt_reset on the head unit over SSH, which sends
// UDS 11 01 (hardReset) to its own diagnostic server; when nbt_reset is not installed, the same request from this PC
// through the car's gateway
const dgram = require('node:dgram');
const net = require('node:net');
const { InstallError } = require('#nbt/errors');
const { RT, SLOT_LINK } = require('#nbt/phone/paths');

const NOT_INSTALLED = 127;
const TESTER = 0xF4;
const HEAD_UNIT = 0x63;
const HSFZ_PORT = 6801;
const IDENT_PORT = 6811;
const HARD_RESET = 1;

const RESET_COMMAND = `R='${RT}'; S='${SLOT_LINK}'; test -x $S/nbt_reset || S=$R/slot-\`sed 1q $R/slot 2>/dev/null\`; ` +
  'test -x $S/nbt_reset || S=$R; test -x $S/nbt_reset || exit 127; LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib $S/nbt_reset';

// true when nbt_reset ran, false when it is not installed
async function resetOverSsh(session, log) {
  log('Restarting the head unit (nbt_reset) ...');
  let result;
  try {
    result = await session.execute(RESET_COMMAND, { timeout: 30, check: false });
  } catch (error) {
    // a drop while nbt_reset runs is what a restart looks like, but it does not prove one
    if (/Connection lost/.test(error.message) && error.started) {
      throw new InstallError('Restart not confirmed: the connection dropped while nbt_reset ran. Connect again to ' +
        'see whether the head unit restarted.');
    }
    if (/Connection lost/.test(error.message)) {
      throw new InstallError('The connection dropped before the head unit took the restart command. Connect again ' +
        'and check whether it restarted before you try again.');
    }
    throw error;
  }
  if (result.code === NOT_INSTALLED) return false;
  if (result.code !== 0) {
    throw new InstallError('nbt_reset failed (' + result.code + '): ' + Buffer.concat([result.stdout, result.stderr]).toString().trim());
  }
  return true;
}

// every gateway that answers within the timeout; more than one means more than one car on the link
function discoverGateways(localAddress, timeout = 4000) {
  return new Promise(resolve => {
    const socket = dgram.createSocket('udp4');
    const found = new Set();
    const done = () => { clearTimeout(timer); socket.close(); resolve([...found]); };
    const timer = setTimeout(done, timeout);
    socket.on('error', done);
    socket.on('message', (_data, remote) => found.add(remote.address));
    socket.bind({ address: localAddress, port: 0 }, () => {
      socket.setBroadcast(true);
      const request = Buffer.alloc(6);
      request.writeUInt32BE(0, 0);
      request.writeUInt16BE(0x0011, 4);
      socket.send(request, IDENT_PORT, '169.254.255.255');
    });
  });
}

function frame(control, payload) {
  const header = Buffer.alloc(6);
  header.writeUInt32BE(payload.length, 0);
  header.writeUInt16BE(control, 4);
  return Buffer.concat([header, payload]);
}

// each answer may extend the wait for the next one, but never past a fixed limit from the start
function resetThroughGateway(gateway, localAddress, log, timeout = 5000, limit = 30000) {
  const request = frame(0x0001, Buffer.from([TESTER, HEAD_UNIT, 0x11, HARD_RESET]));
  return new Promise((resolve, reject) => {
    const socket = net.connect({ host: gateway, port: HSFZ_PORT, localAddress });
    let buffer = Buffer.alloc(0);
    let retries = 0;
    let timer;
    const deadline = setTimeout(() => done(new InstallError('The gateway did not confirm the reset within ' +
      limit / 1000 + ' seconds. Check whether the head unit restarted before you try again.')), limit);
    const done = error => {
      clearTimeout(timer);
      clearTimeout(deadline);
      socket.destroy();
      error ? reject(error) : resolve();
    };
    const wait = () => { clearTimeout(timer); timer = setTimeout(() => done(new InstallError('No answer from the gateway.')), timeout); };
    socket.on('error', error => done(new InstallError('Cannot reach the gateway ' + gateway + ': ' + error.message)));
    socket.on('connect', () => { socket.write(request); wait(); });
    socket.on('data', chunk => {
      buffer = Buffer.concat([buffer, chunk]);
      while (buffer.length >= 6) {
        const length = buffer.readUInt32BE(0);
        const control = buffer.readUInt16BE(4);
        if (length > 4096) return done(new InstallError('Invalid answer from the gateway.'));
        if (buffer.length < 6 + length) return;
        const body = buffer.subarray(6, 6 + length);
        buffer = buffer.subarray(6 + length);
        if (control === 0x0002) continue;
        if (control === 0x0012) { socket.write(frame(0x0013, Buffer.from([TESTER]))); continue; }
        if (control !== 0x0001 || body.length < 2) continue;
        const uds = body.subarray(2);
        if (uds[0] === 0x51 && uds[1] === HARD_RESET) {
          log('The head unit accepted the reset.');
          return done();
        }
        if (uds.length >= 3 && uds[0] === 0x7F && uds[1] === 0x11) {
          if (uds[2] === 0x78) { wait(); continue; }
          if (uds[2] === 0x21 && retries < 3) {
            retries += 1;
            setTimeout(() => socket.write(request), 250);
            wait();
            continue;
          }
          return done(new InstallError('The head unit refused the reset (7F 11 ' + uds[2].toString(16).padStart(2, '0') + ').'));
        }
        return done(new InstallError('Unexpected answer from the gateway: ' + uds.toString('hex')));
      }
    });
  });
}

async function restartHeadUnit(session, localAddress, log, { findGateways = discoverGateways } = {}) {
  if (session && await resetOverSsh(session, log)) {
    log('The head unit is restarting.');
    return;
  }
  log('nbt_reset is not on the head unit, sending the reset through the car\'s gateway ...');
  // the gateway is looked for only on the link the SSH session uses
  const link = session?.linkAddress ?? localAddress;
  if (!link) throw new InstallError('Cannot tell which network adapter leads to the head unit. Choose it under Network adapter.');
  const gateways = await findGateways(link);
  if (!gateways.length) throw new InstallError('Could not find the car\'s gateway on the ENET link.');
  if (gateways.length > 1) throw new InstallError('More than one car answered on the ENET link, so the restart was not sent.');
  const [gateway] = gateways;
  localAddress = link;
  log('Gateway ' + gateway);
  await resetThroughGateway(gateway, localAddress, log);
  log('The head unit is restarting.');
}

module.exports = { restartHeadUnit, resetThroughGateway, RESET_COMMAND };
