// SPDX-License-Identifier: GPL-3.0-only
// until the disclaimer is accepted, requests to GitHub wait and everything else that uses the network is refused
const FREE = ['installer:initialize', 'installer:adapters'];
const WAITING = ['installer:releases', 'installer:update-check'];

function consentGate({ read }) {
  const accepted = Promise.withResolvers();

  return (channel, listener) => async (args, peer) => {
    if (channel === 'installer:consent') {
      const answer = await listener(args, peer);
      if (!answer.error) accepted.resolve();
      return answer;
    }
    if (!FREE.includes(channel) && !await read()) {
      if (!WAITING.includes(channel)) return { error: 'Accept the disclaimer first.' };
      await accepted.promise;
    }
    return listener(args, peer);
  };
}

module.exports = { consentGate };
