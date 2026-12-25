// SPDX-License-Identifier: GPL-3.0-only
// the tables of the detected control units take the place of others, also of those chosen by hand
(function (root) {
  // replaced names the tables that had been chosen and were of another control unit
  function useDetected(current, found, defaults) {
    const values = { ...current };
    const replaced = [];
    for (const [key, table] of Object.entries(found)) {
      const chosen = current[key] !== defaults[key];
      // a control unit without a table in this version leaves the choice alone
      if (current[key] === table || (chosen && !table)) continue;
      if (chosen) replaced.push(current[key]);
      values[key] = table;
    }
    return { values, replaced, changed: Object.keys(found).some(key => values[key] !== current[key]) };
  }

  if (typeof module === 'object' && module.exports) module.exports = { useDetected };
  else root.useDetected = useDetected;
})(this);
