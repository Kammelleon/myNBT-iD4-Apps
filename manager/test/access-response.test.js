// SPDX-License-Identifier: GPL-3.0-only
// a missing reply or oversized SSH response cannot stand in for an empty successful result
const assert = require('node:assert/strict');
const { EventEmitter } = require('node:events');
const { test } = require('node:test');
const { execute } = require('#nbt/ssh-exec');
const { checkAccess, SYSTEM, HMI_DIRECTORY } = require('#nbt/access');

function response(fault) {
  const client = new EventEmitter();
  let stopped = 0;
  client.exec = (command, callback) => {
    const channel = new EventEmitter();
    channel.stderr = new EventEmitter();
    channel.close = () => { stopped++; };
    channel.end = () => {
      if (command === SYSTEM) channel.emit('data', Buffer.from('QNX\nx86\n6.5\n'));
      else {
        assert.equal(command, HMI_DIRECTORY);
        fault(channel);
      }
      channel.emit('close', 0);
    };
    callback(null, channel);
  };
  return {
    run: () => checkAccess({ execute: (command, opts) => execute(client, command, opts) }),
    stopped: () => stopped,
  };
}

test('split stdout, split stderr and combined excess close the channel and reject the reply', async () => {
  for (const [out, err] of [[257, 0], [0, 257], [150, 107]]) {
    const unit = response(channel => {
      for (let i = 0; i < out; ++i) channel.emit('data', Buffer.from('a'));
      for (let i = 0; i < err; ++i) channel.stderr.emit('data', Buffer.from('b'));
    });
    await assert.rejects(unit.run(), /exceeded the size limit/);
    assert.equal(unit.stopped(), 1);
  }
});

test('any unexpected HMI output is rejected even with a zero exit status', async () => {
  const unit = response(channel => channel.stderr.emit('data', Buffer.from('warning')));
  await assert.rejects(unit.run(), /HMI data directory/);
});

test('a QNX 6.5 x86 server can return an empty result from the directory check', async () => {
  const unit = response(() => {});
  assert.deepEqual(await unit.run(), { system: 'QNX 6.5 x86', hmi: true });
});
