// SPDX-License-Identifier: GPL-3.0-only
// what goes wrong in the simulated car, chosen by a test or on its command line
const NAMES = ['silent', 'second-gateway', 'drop-on', 'drop-after', 'lock-left', 'reset-refused', 'slow'];

function createFaults(chosen = {}) {
  const values = new Map();
  let matches = 0;
  const set = (name, value = true) => {
    if (!NAMES.includes(name)) throw new Error('Unknown fault: ' + name);
    matches = 0;
    values.set(name, value);
  };
  for (const [name, value] of Object.entries(chosen)) set(name, value);

  // drop-after counts the commands that contain drop-on, or every command without it
  function drops(command) {
    if (!values.get('drop-on') && !values.get('drop-after')) return false;
    if (!command.includes(values.get('drop-on') || '')) return false;
    matches += 1;
    if (matches !== Number(values.get('drop-after') || 1)) return false;
    values.delete('drop-on');
    values.delete('drop-after');
    return true;
  }
  function take(name) {
    const value = values.get(name);
    values.delete(name);
    return value;
  }
  return { set, take, get: name => values.get(name), clear: () => values.clear(), drops };
}

module.exports = { NAMES, createFaults };
