// SPDX-License-Identifier: GPL-3.0-only
// turn an installer error into a short title and one line of advice; the full error stays in the log
(function (root) {
  const RULES = [
    [/^Restart not confirmed\. (.*)/, (_, reason) => ['Restart not confirmed', reason]],
    [/^Another Manager holds the lock\. (.*)/, (_, advice) => ['Another Manager holds the lock', advice]],
    [/^xDrive is off\. (.*)/, (_, advice) => ['xDrive is off', advice]],
    [/^xDrive not read: (.*)/, (_, reason) => ['Can\'t tell whether xDrive is on', reason]],
    [/^(Only QNX .*|Remove NbtAad .*)/, (_, reason) => ['Phone installation blocked', reason]],
    [/^SSH login succeeded, but the system/, () => ['System check failed',
      'SSH login worked. The server did not report a supported QNX 6.5 x86 system. Check the address and port.']],
    [/^SSH login succeeded, but the HMI/, () => ['HMI folder unavailable',
      'SSH login worked. Check the address and whether your account can access the HMI data folder.']],
    [/^Login failed/, () => ['Wrong password', 'The head unit didn\'t accept this user and password.']],
    [/^No connection to (\S+?):(\d+)/, (_, host, port) => ['Can\'t reach the head unit',
      'Nothing answered at ' + host + ':' + port + '. Check the ENET cable and the ignition, or search for it.']],
    [/^No ENET link/, () => ['No ENET connection',
      'Plug in the ENET cable and turn on the ignition. Windows needs about a minute to set up the connection.']],
    [/^No ENET gateway/, () => ['No head unit found',
      'Nothing answered over ENET. Check the cable and the ignition, then try again.']],
    [/^No head unit over Wi-Fi/, () => ['No head unit found', 'Cable: check it and the ignition. Wi-Fi: tick "Enable ' +
      'SSH and SFTP on port 8000" in the Developer Options of Android Auto and CarPlay.']],
    [/^macOS may block the connection/, () => ['macOS may block the connection',
      'Allow myNBT Apps Manager under System Settings > Privacy & Security > Local Network, then start it again.']],
    [/^More than one ENET gateway/, () => ['More than one car answered',
      'Connect only the car you want to use, or choose its network adapter.']],
    [/^The open sequence failed after it began/, () => ['Opening SSH did not finish',
      'SSH may be open now. Check the unit again. If it is unlocked, connect and use Close SSH to restore it.']],
    [/^The unit accepted the open sequence but SSH was not confirmed/, () => ['SSH is not confirmed yet',
      'It may still be starting. Wait a moment, then check the unit again.']],
    [/^(The close attempt could not be verified|A previous close of this unit was never confirmed)/, () =>
      ['SSH may still be open', 'Closing was not confirmed. Check the unit again. If it is still unlocked, the NBT may need a restart. Connect again and use Restart NBT in the Manager.']],
    [/^The forced close could not be confirmed/, () => ['SSH may still be open',
      'The close was not confirmed. Run Check SSH again. If it is still unlocked, the NBT may need a restart. Connect again and use Restart NBT in the Manager.']],
    [/^This SSH check has expired/, () => ['Run Check SSH again', 'The check that offered this close is no longer current.']],
    [/^Could not confirm this unit has no saved state/, () => ['Run Check SSH again',
      'Run Check SSH again. If Close SSH appears after connecting, use it to restore the saved state.']],
    [/^Could not read the network adapters/, () => ['Could not read the network adapters',
      'Nothing was sent to the head unit. Try again.']],
    [/^No SSH server found/, () => ['No SSH server found', 'Check the ENET cable and the ignition, then search again.']],
    [/^SSH login not finished/, () => ['The head unit is too slow',
      'It answered, but the login did not finish. Restart the NBT and try again.']],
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
    [/^Unknown files left in (\S+): (.+)/, (_, folder, files) => ['Files left on the head unit',
      files + ' in ' + folder + ' may be from a newer Apps Manager. Get the latest one and uninstall again.']],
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
