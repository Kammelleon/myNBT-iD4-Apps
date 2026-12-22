// SPDX-License-Identifier: GPL-3.0-only
// The UDS sequence that opens (and closes) the head unit's SSH service over ENET diagnostics.
// A positive reply to FD AC is not an open port: the caller must still verify a real SSH banner.
const { InstallError } = require('../errors');
const { calculateKey } = require('./seed-key');

const HU = 0x63;                 // the NBT's diagnostic address behind the gateway
const NBT_BTLD = 0x00001275;
const SVK_TYPES = {
  0x01: 'HWEL', 0x02: 'HWAP', 0x03: 'HWFR', 0x04: 'GWTB', 0x05: 'CAFD',
  0x06: 'BTLD', 0x07: 'FLSL', 0x08: 'SWFL', 0x09: 'SWFF', 0x0d: 'SWFK',
};

const hex = buffer => Buffer.from(buffer).toString('hex').replace(/../g, '$& ').trim().toUpperCase();
const label = entry =>
  (SVK_TYPES[entry.kind] || 'TYPE_' + entry.kind.toString(16)) + '_' +
  entry.number.toString(16).padStart(8, '0') + '_' + entry.version.join('_');
const sameIdentity = (a, b) =>
  a.length === b.length && a.every((e, i) => label(e) === label(b[i]));

// F101: a seven-byte header, optional padding, then count * eight-byte software records
function parseSvk(response) {
  if (response.length < 3 || response[0] !== 0x62 || response[1] !== 0xf1 || response[2] !== 0x01) {
    throw new InstallError('Identification response is not DID F101.');
  }
  const body = response.subarray(3);
  if (body.length < 7) throw new InstallError('Truncated identification (SVK) header.');
  const count = body.readUInt16BE(2);
  if (count < 1 || count > 512 || body.length < 7 + count * 8) {
    throw new InstallError('Invalid identification record count.');
  }
  const start = body.length - count * 8;
  if (start - 7 > 64) throw new InstallError('Unrecognized identification header length.');
  const entries = [];
  for (let offset = start; offset < body.length; offset += 8) {
    const item = body.subarray(offset, offset + 8);
    entries.push({ kind: item[0], number: item.readUInt32BE(1), version: [item[5], item[6], item[7]] });
  }
  const btld = entries.filter(entry => entry.kind === 0x06);
  if (btld.length !== 1 || btld[0].number !== NBT_BTLD) {
    throw new InstallError('Only the original NBT (BTLD 00001275) is supported; this unit is different.');
  }
  if (!entries.some(entry => entry.kind === 0x01)) {
    throw new InstallError('Identification has no hardware record; the head unit cannot be verified.');
  }
  return entries;
}

async function identify(client) {
  return parseSvk(await client.request(HU, [0x22, 0xf1, 0x01]));
}

async function readHuIp(client, localAddresses = []) {
  const response = await client.request(HU, [0x22, 0x17, 0x2a]);
  if (response.length < 8 || response[0] !== 0x62 || response[1] !== 0x17 || response[2] !== 0x2a ||
      response[3] !== 0) {
    throw new InstallError('Unrecognized head-unit IP response.');
  }
  const octets = [response[4], response[5], response[6], response[7]];
  const ip = octets.join('.');
  // the port-22 check must reach the head unit, never this machine or a broadcast: reject non-unicast
  if (octets[0] === 0 || octets[0] === 127 || octets[0] >= 224 || octets.every(o => o === 255)) {
    throw new InstallError('The head unit reported a non-routable IP (' + ip + ').');
  }
  // the probe binds to a local adapter, so a unit IP equal to any address on this PC would check the PC, not the car
  if (localAddresses.includes(ip)) {
    throw new InstallError('The head unit reported this PC\'s own address (' + ip + '); the port check ' +
      'would not reach the vehicle.');
  }
  return ip;
}

async function readVin(client) {
  const response = await client.request(HU, [0x22, 0xf1, 0x90]);
  if (response.length < 3 || response[0] !== 0x62 || response[1] !== 0xf1 || response[2] !== 0x90) {
    throw new InstallError('VIN response is not DID F190.');
  }
  const vin = response.subarray(3).toString('latin1');
  if (!/^[A-HJ-NPR-Z0-9]{17}$/.test(vin)) throw new InstallError('Unrecognized VIN response.');
  return vin;
}

// 0 = debug package off (SSH closed), 1 = on (SSH open), 0xFF = undefined
async function readDebugState(client) {
  const response = await client.request(HU, [0x31, 0x03, 0xa0, 0xb0]);
  if (response.length !== 5 || response[0] !== 0x71 || response[1] !== 0x03 ||
      response[2] !== 0xa0 || response[3] !== 0xb0 || ![0x00, 0x01, 0xff].includes(response[4])) {
    throw new InstallError('Unrecognized debug-state response: ' + hex(response));
  }
  return response[4];
}

function expectRoutine(response, routine) {
  const want = Buffer.from([0x71, 0x01, routine >> 8, routine & 0xff]);
  if (!response.equals(want)) {
    throw new InstallError('Routine ' + routine.toString(16).toUpperCase() +
      ' did not confirm; no success assumed: ' + hex(response));
  }
}

async function extendedSession(client) {
  const session = await client.request(HU, [0x10, 0x03]);
  if (session[0] !== 0x50 || session[1] !== 0x03 || ![2, 6].includes(session.length)) {
    throw new InstallError('The head unit refused the extended diagnostic session.');
  }
}

// FD2E challenge -> seed -> key -> FD2F response -> FDAC open. Identity is re-read and must not have moved.
async function openSsh(client, expected, log = () => {}) {
  for (let i = 0; i < 2; i += 1) {
    if (!sameIdentity(await identify(client), expected)) {
      throw new InstallError('The head unit identity changed; the unlock was not started.');
    }
  }
  await extendedSession(client);
  const challenge = await client.request(HU, [0x31, 0x01, 0xfd, 0x2e, 0xff, 0xff, 0xff, 0xff]);
  if (challenge.length !== 12 || challenge[0] !== 0x71 || challenge[1] !== 0x01 ||
      challenge[2] !== 0xfd || challenge[3] !== 0x2e) {
    throw new InstallError('Unexpected challenge layout; no security response was sent.');
  }
  const seed = challenge.subarray(4);
  log('Seed received; computing the security response.');
  const key = calculateKey(seed);
  const submit = Buffer.concat([Buffer.from([0x31, 0x01, 0xfd, 0x2f, 0x00, 0x00, 0x00, 0x20]), key]);
  expectRoutine(await client.request(HU, submit), 0xfd2f);
  log('Security response accepted; opening the SSH service.');
  expectRoutine(await client.request(HU, [0x31, 0x01, 0xfd, 0xac]), 0xfdac);
}

// restore the service to off; the caller verifies debug=0 and a refused port 22 afterwards
async function closeSsh(client) {
  await extendedSession(client);
  const result = await client.request(HU, [0x31, 0x01, 0xa0, 0xb0]);
  expectRoutine(result, 0xa0b0);
}

module.exports = {
  HU, parseSvk, identify, readHuIp, readVin, readDebugState, openSsh, closeSsh, sameIdentity, label,
};
