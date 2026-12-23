// SPDX-License-Identifier: GPL-3.0-only
// 169.254 neighbours the computer already knows, read from its ARP table
const { execFile } = require('node:child_process');

const usable = (address, mac, hosts) =>
  !/^ff[-:]ff/i.test(mac) && !address.endsWith('.255') && !hosts.includes(address);

// "arp -a" has one section per adapter; with an adapter address, only the section of that adapter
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

function arpNeighbours(adapter) {
  return new Promise(resolve => {
    execFile('arp', ['-a'], { timeout: 3000, windowsHide: true },
      (error, stdout) => resolve(error ? [] : parseArp(stdout, adapter)));
  });
}

module.exports = { arpNeighbours, parseArp };
