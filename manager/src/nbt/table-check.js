// SPDX-License-Identifier: GPL-3.0-only
// a diesel's engine table has to be the car's own: the next table reads the same DID with another scale
const { InstallError } = require('./errors');
const { detectedTables } = require('./identify');
const { listed } = require('./profiles');

const ENGINE = '12';

// detect names the control units of this connection; it runs only when nothing did so yet
async function checkEngineTable(session, settings, detect, log) {
  const chosen = (settings?.dids ?? settings)?.[ENGINE];
  if (!listed(chosen) || detectedTables(session)?.[ENGINE] === chosen) return;
  let scan;
  if (!detectedTables(session)?.[ENGINE]) {
    log('Asking the engine control unit whether it is ' + chosen + ' ...');
    scan = await detect();
  }
  const found = detectedTables(session)?.[ENGINE];
  if (found === chosen) return;
  if (found) {
    throw new InstallError('The chosen engine table ' + chosen + ' is of another engine. This car has ' + found +
      '. Press Detect control units, or choose ' + found + '.');
  }
  const index = scan?.units?.find(unit => unit.ecu === ENGINE)?.index;
  const reason = scan?.stopped ?? (index ? 'It has the unknown index ' + index + '.' :
    'It did not answer. Switch the ignition on and try again.');
  throw new InstallError('Cannot confirm that the engine control unit is ' + chosen + '. ' + reason +
    ' With Not selected the app installs without the engine values.');
}

module.exports = { checkEngineTable };
