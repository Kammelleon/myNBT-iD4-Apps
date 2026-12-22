// SPDX-License-Identifier: GPL-3.0-only
// keep one verified SSH fingerprint per endpoint in the Windows user's profile
const { createHash, randomUUID } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { InstallError } = require('#nbt/errors');

function endpoint({ host, port }) {
  if (typeof host !== 'string' || !/^[a-zA-Z0-9._:-]{1,253}$/.test(host.trim()) ||
      !Number.isInteger(port) || port < 1 || port > 65535) {
    throw new InstallError('Enter an SSH host and a port from 1 to 65535.');
  }
  const name = host.trim().toLowerCase();
  return (name.includes(':') ? '[' + name + ']' : name) + ':' + port;
}

function recordPath(folder, address) {
  return join(folder, createHash('sha256').update(address).digest('hex') + '.json');
}

function valid(value) {
  return typeof value === 'string' && /^SHA256:[a-zA-Z0-9+/]{43}$/.test(value);
}

async function read(path, address) {
  try {
    const saved = JSON.parse(await fs.readFile(path, 'utf8'));
    if (saved?.address === address && valid(saved.fingerprint)) return saved.fingerprint;
  } catch (error) {
    if (error.code === 'ENOENT') return null;
  }
  throw new InstallError('Cannot read the saved SSH key. Check your local profile before connecting.');
}

function mismatch() {
  return new InstallError('SSH host key changed. Verify the unit independently. No password was sent.');
}

async function save(folder, path, address, fingerprint) {
  const temp = join(folder, randomUUID() + '.tmp');
  try {
    await fs.mkdir(folder, { recursive: true, mode: 0o700 });
    await fs.writeFile(temp, JSON.stringify({ address, fingerprint }) + '\n',
      { flag: 'wx', mode: 0o600, flush: true });
    // another Manager may have saved a different key while the confirmation was open
    await fs.link(temp, path);
  } catch (error) {
    if (error.code !== 'EEXIST' || await read(path, address) !== fingerprint) {
      throw new InstallError('Could not save this SSH key on the PC. Disconnected before any head unit operation.');
    }
  } finally {
    await fs.unlink(temp).catch(() => {});
  }
}

function hostKeys(userData, prompt) {
  const folder = join(userData, 'ssh-hosts');

  function login(options, sender) {
    const address = endpoint(options);
    const path = recordPath(folder, address);
    let approved;
    let firstUse = false;
    async function verifyHostKey({ fingerprint, type }, signal) {
      if (!valid(fingerprint)) throw new InstallError('Invalid SSH host key.');
      if (approved) {
        if (approved !== fingerprint) throw mismatch();
        return true;
      }
      const saved = await read(path, address);
      if (saved && saved !== fingerprint) throw mismatch();
      if (!saved) {
        const accepted = !signal.aborted &&
          await prompt(sender, { action: 'confirm', address, type, fingerprint }, signal);
        if (accepted !== true || signal.aborted) {
          throw new InstallError('SSH host key not confirmed. No password was sent.');
        }
        const latest = await read(path, address);
        if (latest && latest !== fingerprint) throw mismatch();
        firstUse = !latest;
      }
      if (signal.aborted) throw new InstallError('SSH host key not confirmed.');
      approved = fingerprint;
      return true;
    }
    async function remember() {
      if (!approved) throw new InstallError('SSH host key verification is required.');
      const saved = await read(path, address);
      if (!saved && firstUse) await save(folder, path, address, approved);
      else if (approved !== saved) throw new InstallError('Saved SSH key changed during login. Disconnected.');
    }
    return { verifyHostKey, remember };
  }

  async function manage(options, sender) {
    const address = endpoint(options);
    const path = recordPath(folder, address);
    const fingerprint = await read(path, address);
    const forget = await prompt(sender, { action: 'manage', address, fingerprint });
    if (fingerprint && forget === true) {
      if (await read(path, address) !== fingerprint) throw new InstallError('Saved SSH key changed. Check again.');
      await fs.unlink(path);
      return { forgotten: true };
    }
    return { forgotten: false };
  }

  return { login, manage };
}

module.exports = { endpoint, hostKeys };
