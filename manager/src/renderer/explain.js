// SPDX-License-Identifier: GPL-3.0-only
// turn an installer error into a short title and one line of advice; the full error stays in the log
(function (root) {
  const RULES = [
    [/^Login failed/, () => ['Wrong password',
      'The head unit refused this user or password. Check the root password and try again.']],
    [/^No connection to (\S+?):(\d+)/, (_, host, port) => ['Head unit not reachable',
      'Nothing answered at ' + host + ', port ' + port + '. Check the ENET cable and the ignition, or use the search.']],
    [/^No ENET link/, () => ['No ENET connection',
      'This PC has no 169.254 address. Plug in the ENET cable, switch the ignition on and wait a minute for Windows to set it up.']],
    [/^No head unit found/, () => ['No head unit found',
      'Check that the ENET cable is plugged in and the ignition is on, then search again.']],
    [/^SSH error: Connection lost/, () => ['Connection lost',
      'The head unit stopped answering. It may have restarted or gone to sleep. Connect again.']],
    [/^Timeout:/, () => ['The head unit did not answer in time', 'Connect again and retry.']],
    [/^Missing framework symbols: (.+)/, (_, names) => ['This head unit is not supported',
      'Its iDrive software lacks functions the page needs (' + names + '), so nothing was installed.']],
    [/^(Invalid head unit framework library|Could not read framework library)/, () => ['Could not check the head unit',
      'Reading its iDrive libraries failed. Connect again and retry.']],
    [/^(Read-back mismatch|Invalid checksum)/, () => ['A file did not copy correctly',
      'The copy on the head unit differs from the original. Install again; if it repeats, its storage may be full.']],
    [/^(Page directory is a symbolic link|Page path is not a directory|Expected a regular page file)/, () =>
      ['Unexpected files on the head unit', 'Something else is using the page folder, so nothing was changed.']],
    [/^The head unit has a package of /, () =>
      ['An older phone package is installed', 'Uninstall it, restart iDrive, then install the new package.']],
    [/^Payload missing/, () => ['The app package is missing', 'Use a build of the Apps Manager that includes this app.']],
    [/^(Invalid payload|Payload damaged)/, () => ['This installer is damaged', 'Download it again.']],
    [/^Install \S+ before/, () => ['Install the page first', 'This tool needs the page on the head unit.']],
    [/log unavailable/, () => ['No log yet', 'Open the page in iDrive once, then save the logs again.']],
    [/^Command failed/, () => ['The head unit refused a command', 'Nothing more was changed.']],
    [/^Another operation is in progress/, () => ['Please wait', 'The installer is still busy with the last step.']],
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
