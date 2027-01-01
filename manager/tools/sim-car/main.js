// SPDX-License-Identifier: GPL-3.0-only
// the command line of the simulated car
const { randomBytes } = require('node:crypto');
const { parseArgs } = require('node:util');
const { BUILT_IN_PASSWORD } = require('#nbt/built-in-password');

async function run(startSimCar) {
  const { values } = parseArgs({ options: { host: { type: 'string', default: '127.0.0.1' }, locked: { type: 'boolean' },
    payload: { type: 'string' }, 'hu-ip': { type: 'string' }, 'built-in-password': { type: 'boolean' },
    fault: { type: 'string', multiple: true, default: [] } } });
  const password = values['built-in-password'] ? BUILT_IN_PASSWORD : randomBytes(6).toString('hex');
  const faults = Object.fromEntries(values.fault.map(text => {
    const [name, value = true] = text.split('=');
    return [name, value];
  }));
  const car = await startSimCar({ host: values.host, ssh: values.locked ? 'locked' : 'open', password, faults,
    payload: values.payload, huIp: values['hu-ip'], log: console.log });
  console.log('Simulated car on ' + values.host + ': UDP ' + car.identPort + ', TCP ' + car.gatewayPort +
    ', SSH ' + car.sshPort + (values.locked ? ' locked' : '') + ' root / ' +
    (values['built-in-password'] ? 'the built-in password' : password));
  if (values.host === '0.0.0.0') console.log('In a container: use the Wi-Fi address of the computer that runs it.');
  for (const signal of ['SIGINT', 'SIGTERM']) process.once(signal, () => car.close());
}

function main(startSimCar) {
  run(startSimCar).catch(error => {
    console.error(error.message);
    process.exitCode = 1;
  });
}

module.exports = { main };
