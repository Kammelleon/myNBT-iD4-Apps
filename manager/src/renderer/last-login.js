// SPDX-License-Identifier: GPL-3.0-only
// the address, port and user of the last login made by hand, for the next start; the password is never kept
(function (root) {
  const LAST = 'last-login';
  const isText = value => typeof value === 'string' && value.trim() !== '';
  const isPort = value => Number.isInteger(value) && value >= 1 && value <= 65535;

  // undefined when nothing usable was kept
  function read(storage) {
    try {
      const { host, port, user } = JSON.parse(storage.getItem(LAST));
      return isText(host) && isPort(port) && isText(user) ? { host, port, user } : undefined;
    } catch {
      return undefined;
    }
  }

  // a login works also when the storage does not
  function keep(storage, { host, port, user }) {
    try {
      storage.setItem(LAST, JSON.stringify({ host, port, user }));
    } catch { /* the next start shows the defaults */ }
  }

  const exported = { read, keep };
  if (typeof module === 'object' && module.exports) module.exports = exported;
  else root.lastLogin = exported;
})(this);
