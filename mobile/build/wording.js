// SPDX-License-Identifier: GPL-3.0-only
// the few texts of the Manager that speak of a PC or of Windows, as the phone says them
const PAGE = 'manager/src/renderer/';
// titles for the messages of mobile/node/known-car.js, session-guard.js and mobile/www/permission.js
const OWN_RULES = `  const RULES = [
    [/^Nothing was sent to this car\\. (.*)/, (_, advice) => ['Stopped, nothing was sent', advice]],
    [/^The car did not say which one it is\\. (.*)/, (_, advice) => ['The car did not say which one it is', advice]],
    [/^The connection changed while the app asked\\. (.*)/, (_, advice) => ['The connection changed', advice]],
    [/^Interrupted\\. (.*)/, (_, advice) => ['Interrupted', advice]],
    [/^Restart not sent\\. (.*)/, (_, advice) => ['Restart not sent', advice]],
    [/^Another Manager holds the lock/, () => ['The head unit is still locked for a change',
      'If no other Manager is at work, an earlier change was interrupted. Restart the head unit by hand: hold the ' +
      'volume knob until the screen goes black, up to a minute. Then connect again.']],
    [/^The app has no access to devices on your network/, () => ['No access to your network',
      'Turn on Local Network for this app in the settings of the phone.']],
`;
const WORDS = {
  [PAGE + 'index.html']: [
    ['The PC\'s network port the ENET cable', 'The phone\'s network port the ENET cable'],
    ['Pick one yourself if the PC has several.', 'Pick one yourself if the phone has several.'],
  ],
  [PAGE + 'explain.js']: [
    ['  const RULES = [\n', OWN_RULES],
    ['Windows needs about a minute to set up the connection.', 'The phone needs a moment to set up the connection.'],
    ['Check this PC\\\'s internet connection', 'Check this phone\\\'s internet connection'],
  ],
  [PAGE + 'releases.js']: [['Connect this PC to the internet once', 'Connect this phone to the internet once']],
  'manager/src/nbt/discover.js': [['this PC has no 169.254 address', 'this phone has no 169.254 address']],
  'manager/src/nbt/enet/unlock.js': [['reported this PC\\\'s own address', 'reported this phone\\\'s own address']],
  'manager/src/nbt/enet/state.js': [['state record on the PC: ', 'state record on the phone: ']],
  'manager/src/nbt/enet/index.js': [['fix the PC-side record. ', 'fix the record on the phone. ']],
  'manager/src/nbt/phone/logs.js': [['(on the PC; the head unit', '(on the phone; the head unit']],
};

function replaceOnce(file, text, from, to) {
  if (text.split(from).length !== 2) throw new Error(file + ' of the Manager has changed, not found once: ' + from);
  return text.replace(from, () => to);
}

function reword(file, text) {
  return (WORDS[file] ?? []).reduce((now, [from, to]) => replaceOnce(file, now, from, to), text);
}

module.exports = { WORDS, replaceOnce, reword };
