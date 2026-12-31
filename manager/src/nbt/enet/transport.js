// SPDX-License-Identifier: GPL-3.0-only
// One TCP/6801 session to the gateway (ZGW). The target byte routes each UDS request to an ECU;
// a 7F xx 78 "response pending" extends the wait, and a lost link is never read as "the ECU stayed silent".
const net = require('node:net');
const { InstallError } = require('../errors');
const { request: buildRequest, Reader, CONTROL } = require('./frame');

const TESTER = 0xf4;          // tester (diagnostic source) address
const DIAG_PORT = 6801;
const PENDING_LIMIT = 30000;  // total ms allowed while an ECU keeps answering 7F xx 78

class LinkError extends InstallError {}  // the link itself is gone, distinct from a silent ECU

function connect(ip, { timeout = 6000, connect: connector = net.connect, localAddress,
  platform = process.platform } = {}) {
  return new Promise((resolve, reject) => {
    // bind to the adapter that reached the gateway, so every request stays on that one link
    const socket = connector({ host: ip, port: DIAG_PORT, ...(localAddress ? { localAddress } : {}) });
    const reader = new Reader();
    let inflight = null;
    let dead = null;  // once the link is gone it stays gone: the next request fails fast, not as a timeout
    const guard = setTimeout(() => {
      socket.destroy();
      reject(new InstallError('Gateway ' + ip + ' did not accept diagnostics on port ' + DIAG_PORT + '.'));
    }, timeout);

    function fail(error) {
      if (inflight) {
        const pending = inflight;
        inflight = null;
        clearTimeout(pending.timer);
        pending.reject(error);
      }
    }
    socket.on('data', chunk => {
      if (!inflight) return;  // nothing is awaited: idle bytes are stale and would be cleared anyway, so never buffer them
      reader.push(chunk);
      let frame;
      try {
        while ((frame = reader.next())) deliver(frame);
      } catch (error) {
        fail(error);
        socket.destroy();
      }
    });
    socket.on('error', error => {
      clearTimeout(guard);
      dead = dead || new LinkError('ENET link lost (' + error.message + ').');
      fail(dead);
      // the gateway has just answered over UDP, which macOS allows without its Local Network permission
      const blocked = platform === 'darwin' && error.code === 'EHOSTUNREACH';
      reject(new InstallError((blocked ? 'macOS may block the connection to ' : 'No ENET connection to ') + ip + ':' +
        DIAG_PORT + ' (' + error.message + ').'));
    });
    socket.on('close', () => {
      dead = dead || new LinkError('The gateway closed the ENET connection.');
      fail(dead);
    });

    function deliver({ control, body }) {
      if (!inflight) return;
      // a gateway HSFZ error word (0x0040-0x00FF) is a failure to report now, not a frame to wait past
      if (control >= 0x0040 && control <= 0x00ff) {
        const pending = inflight;
        inflight = null;
        clearTimeout(pending.timer);
        pending.reject(new InstallError('Gateway HSFZ error 0x' + control.toString(16).padStart(4, '0') +
          ' for ' + pending.label + '.'));
        return;
      }
      if (control !== CONTROL.diagnostic || body.length < 3 || body[0] !== inflight.target || body[1] !== TESTER) {
        return;  // an ack, a status frame, or another ECU's reply
      }
      const resp = body.subarray(2);
      if (resp.equals(inflight.uds)) return;                                          // echo of the request
      // a data callback can run before an overdue timer
      if (Date.now() >= inflight.hardDeadline) return expire();
      if (resp.length >= 3 && resp[0] === 0x7f && resp[1] === inflight.sid && resp[2] === 0x78) {
        schedule(Math.min(Date.now() + inflight.p2, inflight.hardDeadline));          // response pending
        return;
      }
      if (resp[0] !== inflight.positive && !(resp.length >= 2 && resp[0] === 0x7f && resp[1] === inflight.sid)) {
        return;  // a late answer to an earlier request, not this one
      }
      const pending = inflight;
      inflight = null;
      clearTimeout(pending.timer);
      pending.resolve(Buffer.from(resp));
    }
    function expire() {
      const pending = inflight;
      inflight = null;
      clearTimeout(pending.timer);
      pending.reject(new InstallError('No answer from ECU 0x' + pending.target.toString(16) +
        ' to ' + pending.label + '.'));
    }
    function schedule(at) {
      clearTimeout(inflight.timer);
      inflight.deadline = at;
      inflight.timer = setTimeout(expire, Math.max(1, at - Date.now()));
    }

    const session = {
      request(target, uds, { p2 = 6000 } = {}) {
        if (dead) return Promise.reject(dead);  // a link already lost is reported as such, not as a timeout
        if (inflight) return Promise.reject(new InstallError('An ENET request is already in flight.'));
        reader.clear();  // discard anything buffered while idle: it is not a reply to this request
        const payload = Buffer.from(uds);
        return new Promise((ok, no) => {
          inflight = {
            target, uds: payload, sid: payload[0], positive: (payload[0] + 0x40) & 0xff, p2,
            hardDeadline: Date.now() + Math.max(p2, PENDING_LIMIT),
            // only the service and routine bytes, never the whole payload: the key must not reach a log
            label: payload.subarray(0, Math.min(4, payload.length)).toString('hex')
              .replace(/../g, '$& ').trim().toUpperCase() + (payload.length > 4 ? ' ...' : ''),
            resolve: ok, reject: no, timer: null,
          };
          schedule(Date.now() + p2);
          try {
            socket.write(buildRequest(TESTER, target, payload));
          } catch (error) {
            const lost = new LinkError('ENET link lost (' + error.message + ').');
            dead = dead || lost;
            fail(lost);
          }
        });
      },
      close() {
        clearTimeout(guard);
        socket.destroy();
      },
    };
    socket.on('connect', () => {
      clearTimeout(guard);
      resolve(session);
    });
  });
}

module.exports = { connect, TESTER, DIAG_PORT, PENDING_LIMIT, LinkError };
