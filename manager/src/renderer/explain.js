// SPDX-License-Identifier: GPL-3.0-only
// turn an installer error into a short title and one line of advice; the full error stays in the log
(function (root) {
  const RULES = [
    [/^Restart not confirmed\. (.*)/, (_, reason) => ['Restart not confirmed', reason]],
    [/^Another Manager holds the lock\. (.*)/, (_, advice) => ['Another Manager holds the lock', advice]],
    [/^xDrive is off\. (.*)/, (_, advice) => ['xDrive is off', advice]],
    [/^xDrive not read: (.*)/, (_, reason) => ['Can\'t tell whether xDrive is on', reason]],
    [/^(Only QNX .*|Remove NbtAad .*)/, (_, reason) => ['Phone installation blocked', reason]],
    [/^Login failed/, () => ['Wrong password', 'The head unit didn\'t accept this user and password.']],
    [/^No connection to (\S+?):(\d+)/, (_, host, port) => ['Can\'t reach the head unit',
      'Nothing answered at ' + host + ':' + port + '. Check the ENET cable and the ignition, or search for it.']],
    [/^No ENET link/, () => ['No ENET connection',
      'Plug in the ENET cable and turn on the ignition. Windows needs about a minute to set up the connection.']],
    [/^No head unit found/, () => ['No head unit found', 'Check the ENET cable and the ignition, then search again.']],
    [/^SSH error: Connection lost/, () => ['Lost connection to the head unit',
      'The head unit stopped responding. It may have restarted or gone to sleep.']],
    [/^Timeout:/, () => ['No answer from the head unit', 'Connect and try again.']],
    [/^Missing framework symbols: (.+)/, (_, names) => ['This head unit isn\'t supported',
      'Its iDrive software is missing parts this app needs (' + names + '). Nothing was installed.']],
    [/^(Invalid head unit framework library|Could not read framework library)/, () => ['Can\'t check the head unit',
      'Reading its iDrive files failed. Connect and try again.']],
    [/^(Read-back mismatch|Invalid checksum)/, () => ['A file didn\'t copy correctly',
      'Install again.']],
    [/^(Page directory is a symbolic link|Page path is not a directory|Expected a regular page file)/, () =>
      ['Unexpected files on the head unit', 'Something else uses this app\'s folder. Nothing was changed.']],
    [/^The head unit has a package of /, () =>
      ['Old phone package installed', 'Uninstall it, restart iDrive, then install again.']],
    [/^Payload missing/, () => ['App files missing', 'This build of the Apps Manager doesn\'t include this app.']],
    [/^(Invalid payload|Payload damaged)/, () => ['Damaged download', 'Download the Apps Manager again.']],
    [/^(Invalid package|Package damaged|Download damaged)/, () => ['Damaged package',
      'Nothing was installed. Choose another version or try again later.']],
    [/^Download failed: (.*)/, (_, reason) => ['Download failed',
      'Check this PC\'s internet connection and try again (' + reason + ').']],
    [/^Unknown package format\. (.*)/, (_, advice) => ['This version can\'t be installed', advice]],
    [/^Install \S+ before/, () => ['Install the app first', 'This needs the app on the head unit.']],
    [/log unavailable/, () => ['No log yet', 'Open the app in iDrive once, then save the logs again.']],
    [/^Command failed/, () => ['The head unit refused a command', 'Check the status before you try again.']],
    [/^Another operation is in progress/, () => ['Still busy', 'Wait for the current step to finish.']],
  ];

  function explainError(message) {
    const text = String(message ?? '');
    const first = text.split('\n')[0];
    for (const [pattern, explain] of RULES) {
      const match = first.match(pattern);
      if (match) {
        const [title, advice] = explain(...match);
        return { title, advice };
      }
    }
    return { title: 'Something went wrong', advice: first.length > 160 ? first.slice(0, 157) + '…' : first };
  }

  if (typeof module === 'object' && module.exports) module.exports = { explainError };
  else root.explainError = explainError;
})(this);
