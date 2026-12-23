// SPDX-License-Identifier: GPL-3.0-only
// the end-to-end flow: discover, open, then prove the real port 22; and the close that restores it
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { sshState, unlockSsh, restoreSsh, forceCloseSsh } = require('#nbt/enet/index');

const NBT_SVK = Buffer.from('62f101' + '00000002000000' + '01000000010a0b0c' + '0600001275030d01', 'hex');
const SEED = '7e06b80cdb55937b';

// a client that answers by the request it receives; debug can be swapped mid-flow
function unit({ debug = 0x01, loseCloseReply = false } = {}) {
  const sent = [];
  const answers = {
    '22f101': NBT_SVK,
    '22172a': Buffer.from('62172a00a9fec763', 'hex'),               // 169.254.199.99
    '22f190': Buffer.from('62f190' + Buffer.from('WBAXX1234567890AB').toString('hex'), 'hex'),
    '1003': Buffer.from('5003', 'hex'),
    '3101fd2effffffff': Buffer.from('7101fd2e' + SEED, 'hex'),
    '3101fdac': Buffer.from('7101fdac', 'hex'),
    '3101a0b0': Buffer.from('7101a0b0', 'hex'),
  };
  const client = {
    closed: false, sent,
    close() { client.closed = true; },
    async request(_target, uds) {
      const hex = Buffer.from(uds).toString('hex');
      sent.push(hex);
      if (hex.startsWith('3101fd2f00000020')) return Buffer.from('7101fd2f', 'hex');
      if (hex === '3103a0b0') return Buffer.from('7103a0b0' + (debug === 0x01 ? '01' : '00'), 'hex');
      if (hex === '3101a0b0') {
        debug = 0x00;
        if (loseCloseReply) throw new Error('lost close reply');
      }
      const reply = answers[hex];
      if (!reply) throw new Error('unscripted request ' + hex);
      return reply;
    },
  };
  return client;
}

// a clean unit ready to be opened: debug off and port 22 refused, with a durable state record on disk
const clean = extra => ({ discover: async () => ({ ip: '169.254.7.118' }), localAddresses: [],
  tcpState: async () => 'refused', saveState: async () => {}, statePath: 'C:/state/original.json', ...extra });

test('unlock discovers the gateway, opens SSH and verifies the banner', async () => {
  const client = unit({ debug: 0x00 });
  const saved = [];
  const result = await unlockSsh(clean({
    connectTransport: async () => client,
    saveState: async (path, record, opts) => saved.push({ path, phase: record.phase, create: opts?.create }),
    verify: async huIp => { assert.equal(huIp, '169.254.199.99'); return 'SSH-2.0-dropbear'; },
  }));
  assert.deepEqual(result, {
    huIp: '169.254.199.99', vin: 'WBAXX1234567890AB',
    identity: ['HWEL_00000001_10_11_12', 'BTLD_00001275_3_13_1'], banner: 'SSH-2.0-dropbear',
    statePath: 'C:/state/original.json',
  });
  assert.ok(client.closed, 'the diagnostic session is closed before SSH login');
  assert.ok(client.sent.includes('3101fdac'));
  // the original state is written exactly once (create) before opening, then updated to opened
  assert.deepEqual(saved, [
    { path: 'C:/state/original.json', phase: 'opening', create: true },
    { path: 'C:/state/original.json', phase: 'opened', create: undefined },
  ]);
});

test('a throwing log callback does not break an open or its verification', async () => {
  const client = unit({ debug: 0x00 });
  const result = await unlockSsh(clean({
    connectTransport: async () => client,
    verify: async () => 'SSH-2.0-dropbear',
    log: () => { throw new Error('logger boom'); },   // a failing logger must not derail the open
  }));
  assert.equal(result.banner, 'SSH-2.0-dropbear');
});

test('unlock leaves an already-open unit untouched', async () => {
  const client = unit({ debug: 0x00 });
  const result = await unlockSsh(clean({
    connectTransport: async () => client,
    tcpState: async () => 'open',
    probe: async () => 'SSH-2.0-dropbear',
    saveState: async () => assert.fail('no state should be saved for an already-open unit'),
  }));
  assert.deepEqual(result, { huIp: '169.254.199.99',
    identity: ['HWEL_00000001_10_11_12', 'BTLD_00001275_3_13_1'], alreadyOpen: true, banner: 'SSH-2.0-dropbear' });
  assert.ok(!client.sent.includes('3101fdac'), 'no unlock routine is sent');
  assert.ok(!client.sent.includes('3101fd2effffffff'), 'no security challenge is requested');
});

test('unlock neither opens nor claims success when port 22 is open but not SSH', async () => {
  const client = unit({ debug: 0x00 });
  await assert.rejects(unlockSsh(clean({
    connectTransport: async () => client,
    tcpState: async () => 'open',
    probe: async () => { throw new Error('no SSH banner'); },
    saveState: async () => assert.fail('a non-SSH listener must not be unlocked'),
  })), /did not present an SSH banner/);
  assert.ok(!client.sent.includes('3101fdac'), 'no unlock routine is sent');
});

test('a failure during opening carries the saved record path for a later restore', async () => {
  // the state record is written before opening; a drop while opening must still hand back how to recover
  const client = unit({ debug: 0x00 });
  const inner = client.request;
  client.request = (target, uds) => {
    if (Buffer.from(uds).toString('hex') === '3101fd2effffffff') throw new Error('link dropped while opening');
    return inner(target, uds);
  };
  await assert.rejects(unlockSsh(clean({ connectTransport: async () => client })), error => {
    assert.match(error.message, /link dropped while opening/);
    assert.deepEqual(error.recovery, { huIp: '169.254.199.99', vin: 'WBAXX1234567890AB',
      identity: ['HWEL_00000001_10_11_12', 'BTLD_00001275_3_13_1'], statePath: 'C:/state/original.json' });
    return true;
  });
});

test('a failed open after the record is saved warns SSH may be open and points to Check then Close', async () => {
  const client = unit({ debug: 0x00 });
  const inner = client.request;
  client.request = (target, uds) =>   // the enable routine answers with a negative reply, so it never confirms
    (Buffer.from(uds).toString('hex') === '3101fdac' ? Promise.resolve(Buffer.from('7f3122', 'hex')) : inner(target, uds));
  const saved = [];
  await assert.rejects(
    unlockSsh(clean({ connectTransport: async () => client, saveState: async (_p, record) => saved.push(record.phase) })),
    error => {
      assert.match(error.message, /SSH may now be open/);
      assert.match(error.message, /Check SSH, then Close SSH/);   // points to the real controls, not a "Restore" button
      assert.equal(error.recovery.statePath, 'C:/state/original.json');   // recovery is still handed back
      return true;
    });
  assert.deepEqual(saved, ['opening']);   // the original state was saved before the open that then failed
});

test('unlock refuses a unit that is not a clean debug-off, refused start', async () => {
  const client = unit({ debug: 0x01 });   // debug already on: a pre-existing state is never changed
  await assert.rejects(unlockSsh(clean({
    connectTransport: async () => client,
    saveState: async () => assert.fail('no state should be saved when opening is blocked'),
  })), /Opening blocked/);
  assert.ok(!client.sent.includes('3101fdac'), 'no unlock routine is sent');
});

test('unlock refuses to open without a place to save the original state', async () => {
  await assert.rejects(unlockSsh({
    discover: async () => ({ ip: '169.254.7.118' }), tcpState: async () => 'refused',
    connectTransport: async () => unit({ debug: 0x00 }),
  }), /state directory is required/);
});

test('unlock fails loudly when discovery finds no gateway', async () => {
  await assert.rejects(unlockSsh({
    discover: async () => ({ ip: null, answered: [] }),
    connectTransport: async () => unit(),
  }), /No ENET gateway/);
});

test('state reports the identity, VIN and whether port 22 is open', async () => {
  const result = await sshState({
    gatewayIp: '169.254.199.99', localAddresses: [],
    connectTransport: async () => unit({ debug: 0x00 }),
    tcpState: async () => 'refused',
  });
  assert.equal(result.debug, 0);
  assert.equal(result.port, 'refused');
  assert.equal(result.vin, 'WBAXX1234567890AB');
});

const IDENTITY = ['HWEL_00000001_10_11_12', 'BTLD_00001275_3_13_1'];
const RECORD = {
  schema: 'nbt-ssh-state-v1', created_utc: '2026-12-21T00:00:00.000Z', vin: 'WBAXX1234567890AB',
  identity: IDENTITY, gateway: '169.254.7.118', hu_ip: '169.254.199.99', debug_initial: 0,
  ssh_tcp_initial: 'refused', phase: 'opened',
};
// a restore always loads the authoritative record from its file; `record` overrides the loaded fields
const opened = ({ record = {}, ...extra } = {}) => ({ gatewayIp: '169.254.199.99', localAddresses: [],
  tcpState: async () => 'refused', statePath: 'C:/state/original.json',
  loadState: async () => ({ ...RECORD, ...record }), saveState: async () => {}, ...extra });

test('a failed banner check preserves the identity needed to restore SSH', async () => {
  await assert.rejects(unlockSsh(clean({
    connectTransport: async () => unit({ debug: 0x00 }),
    verify: async () => { throw new Error('no banner'); },
  })), error => {
    assert.match(error.message, /may still be coming up.*no banner/);
    assert.deepEqual(error.recovery, { huIp: '169.254.199.99', vin: 'WBAXX1234567890AB',
      identity: IDENTITY, statePath: 'C:/state/original.json' });
    return true;
  });
});

test('restore closes an open service and confirms a refused port 22', async () => {
  const client = unit({ debug: 0x01 });
  const result = await restoreSsh(opened({ connectTransport: async () => client }));
  assert.equal(result.port, 'refused');
  assert.ok(client.sent.includes('3101a0b0'), 'the close routine was sent');
});

test('restore warns that SSH may still be open when the close reply is lost', async () => {
  const client = unit({ loseCloseReply: true });
  await assert.rejects(restoreSsh(opened({ connectTransport: async () => client })),
    /SSH may still be open.*WBAXX1234567890AB.*lost close reply/);
});

test('restore keeps the may-still-be-open warning when a mid-close unit cannot be reached', async () => {
  // a record left in the closing phase means a close was sent but never confirmed; if discovery now fails,
  // the caller must still be told SSH may be open, not just that the gateway did not answer
  await assert.rejects(restoreSsh({
    statePath: 'C:/state/original.json', tcpState: async () => 'refused', saveState: async () => {},
    loadState: async () => ({ ...RECORD, phase: 'closing' }),
    discover: async () => ({ ip: null, reached: true }),   // no gateway answered
    connectTransport: async () => unit({ debug: 0x01 }),
  }), /may still be open.*could not be reached to check again.*No ENET gateway/);
});

test('restore refuses a head unit whose VIN does not match', async () => {
  await assert.rejects(restoreSsh(opened({
    connectTransport: async () => unit({ debug: 0x01 }),
    record: { vin: 'WBAZZ0000000000XY' },
  })), /does not match/);
});

test('restore refuses the same VIN with a different hardware identity', async () => {
  await assert.rejects(restoreSsh(opened({
    connectTransport: async () => unit({ debug: 0x01 }),
    record: { identity: ['HWEL_00000099_10_11_12', 'BTLD_00001275_3_13_1'] },
  })), /does not match/);
});

test('restore will not run without the original-state record file', async () => {
  // the close must be recorded back to the durable file, so a restore without the file path is refused
  await assert.rejects(restoreSsh({ gatewayIp: '169.254.199.99',
    connectTransport: async () => unit({ debug: 0x01 }), tcpState: async () => 'refused' }),
    /record file/);
});

test('restore surfaces a failed final record write without claiming the close failed', async () => {
  // the unit is closed and verified, but recording the closed phase fails; the caller must learn both facts
  const client = unit({ debug: 0x01 });
  await assert.rejects(restoreSsh(opened({
    connectTransport: async () => client,
    saveState: async (path, record) => { if (record.phase === 'closed') throw new Error('disk full'); },
  })), error => {
    assert.match(error.message, /closed and verified.*could not be updated.*disk full/);
    assert.ok(client.sent.includes('3101a0b0'), 'the close routine was still sent and confirmed');
    return true;
  });
});

test('a repeat restore of an already-closed record confirms it without any write', async () => {
  // an already-closed record needs no final write, so a repeat restore sends no close and touches no file;
  // a transient disk error during a redundant write therefore cannot falsely report the record as unfinished
  const client = unit({ debug: 0x00 });
  const result = await restoreSsh(opened({
    connectTransport: async () => client,
    record: { phase: 'closed', closed_utc: '2026-12-21T01:00:00.000Z' },
    saveState: async () => { throw new Error('disk error during a redundant write'); },
  }));
  assert.equal(result.port, 'refused');
  assert.ok(!client.sent.includes('3101a0b0'), 'no close routine is sent to an already-closed unit');
});

test('restore of a mid-close record against a different VIN does not claim it was reached', async () => {
  // a closing record, but the connected unit is a different vehicle: the recorded unit was not reached, so
  // the warning must say it could not be reached, not that it was
  const other = unit({ debug: 0x01 });
  const inner = other.request;
  other.request = (target, uds) => {
    if (Buffer.from(uds).toString('hex') === '22f190') {
      return Promise.resolve(Buffer.from('62f190' + Buffer.from('WBAZZ0000000000XY').toString('hex'), 'hex'));
    }
    return inner(target, uds);
  };
  await assert.rejects(restoreSsh(opened({ record: { phase: 'closing' }, connectTransport: async () => other })),
    /may still be open.*could not be reached to check again.*does not match/);
});

test('restore of a mid-close record says the unit was reached when its debug state is undefined', async () => {
  // a reachable, matching unit that reports an undefined debug state was reached; the warning must not claim
  // the unit could not be contacted
  const base = unit({ debug: 0x01 });
  const inner = base.request;
  base.request = (target, uds) => {
    if (Buffer.from(uds).toString('hex') === '3103a0b0') return Promise.resolve(Buffer.from('7103a0b0ff', 'hex'));
    return inner(target, uds);
  };
  await assert.rejects(restoreSsh(opened({ record: { phase: 'closing' }, connectTransport: async () => base })),
    /may still be open.*was reached but the close could not be confirmed.*undefined debug/);
});

test('restore does not report closed when the port state is unknown', async () => {
  await assert.rejects(restoreSsh(opened({
    connectTransport: async () => unit({ debug: 0x01 }), tcpState: async () => 'unknown',
  })), /Could not confirm/);
});

test('restore rejects a unit whose identity changes during the close', async () => {
  // the final re-identify reports a different unit than the one checked at the start
  const base = unit({ debug: 0x01 });
  let idCalls = 0;
  const inner = base.request;
  base.request = (target, uds) => {
    if (Buffer.from(uds).toString('hex') === '22f101' && ++idCalls >= 2) {
      return Promise.resolve(Buffer.from(
        '62f101' + '00000002000000' + '01000000990a0b0c' + '0600001275030d01', 'hex'));
    }
    return inner(target, uds);
  };
  await assert.rejects(restoreSsh(opened({ connectTransport: async () => base })),
    /changed during the close/);
});

test('restore from a durable record closes the unit and records the closed phase', async () => {
  const client = unit({ debug: 0x01 });
  const saved = [];
  const result = await restoreSsh({
    gatewayIp: '169.254.199.99', tcpState: async () => 'refused',
    connectTransport: async () => client,
    statePath: 'C:/state/original.json',
    loadState: async () => ({ ...RECORD }),
    saveState: async (path, record) => saved.push(record.phase),
  });
  assert.equal(result.port, 'refused');
  assert.ok(client.sent.includes('3101a0b0'), 'the close routine was sent');
  assert.deepEqual(saved, ['closing', 'closed']);
});

test('restore refuses a record whose head-unit address does not match', async () => {
  await assert.rejects(restoreSsh({
    gatewayIp: '169.254.199.99', tcpState: async () => 'refused',
    connectTransport: async () => unit({ debug: 0x01 }),
    statePath: 'C:/state/original.json',
    loadState: async () => ({ ...RECORD, hu_ip: '10.0.0.9' }),
    saveState: async () => {},
  }), /head-unit address changed/);
});

// force-close: close a unit opened by another tool, with no saved record. It verifies the unit against the
// check that offered it, reads no state file and writes none, and proves debug off and port 22 refused after.
const FORCE_TARGET = { vin: 'WBAXX1234567890AB', huIp: '169.254.199.99', identity: IDENTITY, gateway: '169.254.199.99' };
const forceOptions = extra => ({ gatewayIp: '169.254.199.99', localAddresses: [], expected: FORCE_TARGET, ...extra });

test('force-close closes a unit opened elsewhere and confirms a refused port 22', async () => {
  const client = unit({ debug: 0x01 });
  let portCalls = 0;
  const result = await forceCloseSsh(forceOptions({
    connectTransport: async () => client,
    tcpState: async () => (portCalls++ === 0 ? 'open' : 'refused'),
    probe: async () => 'SSH-2.0-dropbear',
  }));
  assert.equal(result.port, 'refused');
  assert.equal(result.alreadyClosed, undefined);
  assert.ok(client.sent.includes('3101a0b0'), 'the close routine was sent');
});

test('force-close reports an already-locked unit without sending anything', async () => {
  const client = unit({ debug: 0x00 });
  const result = await forceCloseSsh(forceOptions({
    connectTransport: async () => client, tcpState: async () => 'refused',
  }));
  assert.equal(result.alreadyClosed, true);
  assert.equal(result.port, 'refused');
  assert.ok(!client.sent.includes('3101a0b0'), 'no close routine is sent to a locked unit');
});

test('force-close refuses when the gateway changed since the check', async () => {
  const client = unit({ debug: 0x01 });
  await assert.rejects(forceCloseSsh(forceOptions({
    connectTransport: async () => client, expected: { ...FORCE_TARGET, gateway: '169.254.9.9' },
    tcpState: async () => 'open', probe: async () => 'SSH-2.0-dropbear',
  })), /gateway changed/);
  assert.ok(!client.sent.includes('3101a0b0'), 'no close routine is sent');
});

test('force-close refuses a head unit whose VIN does not match the check', async () => {
  const client = unit({ debug: 0x01 });
  await assert.rejects(forceCloseSsh(forceOptions({
    connectTransport: async () => client, expected: { ...FORCE_TARGET, vin: 'WBAZZ0000000000XY' },
    tcpState: async () => 'open', probe: async () => 'SSH-2.0-dropbear',
  })), /does not match the one that was checked/);
  assert.ok(!client.sent.includes('3101a0b0'), 'no close routine is sent');
});

test('force-close refuses a unit open on 22 that reports debug off', async () => {
  const client = unit({ debug: 0x00 });
  await assert.rejects(forceCloseSsh(forceOptions({
    connectTransport: async () => client, tcpState: async () => 'open', probe: async () => 'SSH-2.0-dropbear',
  })), /not in a clean open state/);
  assert.ok(!client.sent.includes('3101a0b0'), 'no close routine is sent');
});

test('force-close does not close a non-SSH listener on port 22', async () => {
  const client = unit({ debug: 0x01 });
  await assert.rejects(forceCloseSsh(forceOptions({
    connectTransport: async () => client, tcpState: async () => 'open',
    probe: async () => { throw new Error('no SSH banner'); },
  })), /did not present an SSH banner/);
  assert.ok(!client.sent.includes('3101a0b0'), 'no close routine is sent');
});

test('force-close warns SSH may still be open when the close reply is lost', async () => {
  const client = unit({ debug: 0x01, loseCloseReply: true });
  let portCalls = 0;
  await assert.rejects(forceCloseSsh(forceOptions({
    connectTransport: async () => client,
    tcpState: async () => (portCalls++ === 0 ? 'open' : 'refused'),
    probe: async () => 'SSH-2.0-dropbear',
  })), /forced close could not be confirmed.*WBAXX1234567890AB.*Run Check SSH.*lost close reply/);
});
