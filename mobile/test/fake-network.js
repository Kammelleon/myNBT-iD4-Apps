// SPDX-License-Identifier: GPL-3.0-only
// the phone's network with made-up adapters and answers
const { createNetwork } = require('../node/network');

const entry = address => [{ family: 'IPv4', internal: false, address,
  netmask: address.startsWith('169') ? '255.255.0.0' : '255.255.255.0' }];
const CABLE = { en0: entry('192.168.1.20'), en5: entry('169.254.10.20'), pdp_ip0: entry('10.40.1.2') };
const nobody = { gateway: null, ambiguous: [], sent: 9, sendErrors: {} };

// answers: what each search finds; cars: the VIN behind each address that answers when asked alone
function network({ interfaces = CABLE, answers = {}, cars = {}, touch, onSearch } = {}) {
  const asked = [];
  const alone = [];
  const parts = createNetwork({
    onSearch,
    touch,
    interfaces: () => interfaces,
    sweep: async ({ hosts, localAddress }) => {
      asked.push({ localAddress, hosts: [...hosts] });
      return { ...nobody, ...(typeof answers === 'function' ? answers() : answers) };
    },
    identify: async (ip, { localAddress }) => {
      alone.push(ip + ' from ' + localAddress);
      return ip in cars ? { ip, diagadr: '10', vin: cars[ip] } : null;
    },
  });
  return { ...parts, asked, alone };
}

module.exports = { CABLE, entry, network, nobody };
