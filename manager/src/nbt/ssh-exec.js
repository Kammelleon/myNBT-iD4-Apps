// SPDX-License-Identifier: GPL-3.0-only
const { InstallError } = require('./errors');

function execute(client, command, { stdin, timeout, check, maxOutput = Infinity, strictLimit = false }) {
  return new Promise((resolve, reject) => {
    let channel;
    let settled = false;
    const finish = (error, result) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      client.off('close', disconnected);
      if (error) {
        reject(error);
        channel?.close();
      } else resolve(result);
    };
    // started says whether the head unit had opened the command's channel before the link dropped
    const disconnected = () => finish(Object.assign(new InstallError('SSH error: Connection lost.'), { started: Boolean(channel) }));
    let timer = setTimeout(() => finish(new InstallError('Timeout: ' + command)), 20000);
    client.once('close', disconnected);
    client.exec(command, (error, stream) => {
      if (settled) {
        stream?.close();
        return;
      }
      if (error) {
        finish(new InstallError('SSH error: ' + error.message));
        return;
      }
      channel = stream;
      clearTimeout(timer);
      timer = setTimeout(() => finish(new InstallError('Timeout: ' + command)), timeout * 1000);

      const out = [];
      const err = [];
      let size = 0;
      let code = -1;
      const receive = (chunks, chunk) => {
        if (settled) return;
        if (strictLimit || chunks === out) size += chunk.length;
        if (strictLimit && size > maxOutput) {
          return finish(new InstallError('SSH response exceeded the size limit.'));
        }
        if (size <= maxOutput || chunks === err) chunks.push(chunk);
      };
      stream.on('data', chunk => receive(out, chunk));
      stream.stderr.on('data', chunk => receive(err, chunk));
      stream.once('error', error => finish(new InstallError('SSH error: ' + error.message)));
      stream.once('exit', status => { if (typeof status === 'number') code = status; });
      stream.once('close', status => {
        if (typeof status === 'number') code = status;
        const stdout = size <= maxOutput ? Buffer.concat(out) : Buffer.alloc(0);
        const stderr = Buffer.concat(err);
        if (check && code !== 0) {
          finish(new InstallError('Command failed (' + code + '): ' + command + '\n' + (stderr.length ? stderr : stdout)));
        } else finish(null, { code, stdout, stderr });
      });
      stream.end(stdin);
    });
  });
}

module.exports = { execute };
