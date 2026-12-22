// SPDX-License-Identifier: GPL-3.0-only
// HSFZ framing over ENET: [length:4 BE][control:2 BE][source:1][target:1][UDS...].
// length counts source + target + UDS; the control word is not counted.
const { InstallError } = require('../errors');

const HEADER = 6;
const MAX_BODY = 65536;
const CONTROL = { diagnostic: 0x0001, ack: 0x0002, identification: 0x0011 };

function encode(control, body) {
  const frame = Buffer.alloc(HEADER + body.length);
  frame.writeUInt32BE(body.length, 0);
  frame.writeUInt16BE(control, 4);
  body.copy(frame, HEADER);
  return frame;
}

// a diagnostic request: source and target bytes in front of the UDS payload
function request(source, target, uds) {
  return encode(CONTROL.diagnostic, Buffer.concat([Buffer.from([source, target]), Buffer.from(uds)]));
}

// buffers incoming bytes and hands back one whole frame at a time
class Reader {
  constructor() {
    this.buffer = Buffer.alloc(0);
  }

  push(chunk) {
    this.buffer = this.buffer.length ? Buffer.concat([this.buffer, chunk]) : chunk;
  }

  // drop anything buffered while idle: it cannot belong to the request about to be sent
  clear() {
    this.buffer = Buffer.alloc(0);
  }

  next() {
    if (this.buffer.length < HEADER) return null;
    const length = this.buffer.readUInt32BE(0);
    if (length > MAX_BODY) throw new InstallError('Invalid HSFZ frame from the gateway.');
    if (this.buffer.length < HEADER + length) return null;
    const control = this.buffer.readUInt16BE(4);
    const body = this.buffer.subarray(HEADER, HEADER + length);
    this.buffer = this.buffer.subarray(HEADER + length);
    return { control, body };
  }
}

module.exports = { encode, request, Reader, CONTROL, HEADER, MAX_BODY };
