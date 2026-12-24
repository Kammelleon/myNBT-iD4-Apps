// SPDX-License-Identifier: GPL-3.0-only
// 169.254 neighbours the computer already knows, read from its ARP table
const { execFile } = require('node:child_process');
const os = require('node:os');

const usable = (address, mac, hosts) =>
  !/^ff[-:]ff/i.test(mac) && !address.endsWith('.255') && !hosts.includes(address);

// Windows "arp -a" has one section per adapter; with an adapter address, only the section of that adapter
function parseArp(text, adapter) {
  const hosts = [];
  let section = null;
  for (const line of text.split(/\r?\n/)) {
    const header = line.match(/^\S.*?(\d{1,3}(?:\.\d{1,3}){3})/);
    if (header) {
      section = header[1];
      continue;
    }
    const match = line.match(/^\s+(169\.254\.\d{1,3}\.\d{1,3})\s+([0-9a-f]{2}(?:[-:][0-9a-f]{2}){5})/i);
    if (!match || (adapter && section !== adapter)) continue;
    const [, address, mac] = match;
    if (usable(address, mac, hosts)) hosts.push(address);
  }
  return hosts;
}

// macOS "arp -an" names the interface on every line and drops leading zeros of the hardware address
function parseArpMac(text, interfaceName) {
  const hosts = [];
  for (const line of text.split(/\r?\n/)) {
    const match = line.match(/^\S+ \((169\.254\.\d{1,3}\.\d{1,3})\) at ([0-9a-f]{1,2}(?::[0-9a-f]{1,2}){5}) on (\S+)/i);
    if (!match || (interfaceName && match[3] !== interfaceName)) continue;
    const [, address, mac] = match;
    if (usable(address, mac.split(':').map(part => part.padStart(2, '0')).join(':'), hosts)) hosts.push(address);
  }
  return hosts;
}

function interfaceOf(address, interfaces = os.networkInterfaces()) {
  return Object.keys(interfaces).find(name => interfaces[name]?.some(entry => entry.address === address));
}

function arpNeighbours(adapter, platform = process.platform) {
  const mac = platform === 'darwin';
  return new Promise(resolve => {
    execFile('arp', [mac ? '-an' : '-a'], { timeout: 3000, windowsHide: true }, (error, stdout) => {
      if (error) resolve([]);
      else resolve(mac ? parseArpMac(stdout, adapter && interfaceOf(adapter)) : parseArp(stdout, adapter));
    });
  });
}

module.exports = { arpNeighbours, interfaceOf, parseArp, parseArpMac };
