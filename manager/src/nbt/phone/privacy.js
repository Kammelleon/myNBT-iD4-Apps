// SPDX-License-Identifier: GPL-3.0-only
// filter personal details from diagnostic log bytes
const rules = [
  ['device address (last three bytes)',
    /(?<![0-9A-Fa-f:-])((?:[0-9A-Fa-f]{2}[:-]){2}[0-9A-Fa-f]{2})(?:[:-][0-9A-Fa-f]{2}){3}(?![0-9A-Fa-f:-])/g,
    '$1:xx:xx:xx'],
  ['phone name',
    /(?<![A-Za-z])name: "[^\r\n]*?"(?=, [A-Za-z]+: |[ \t]*[}\r\n]|$)/g, 'name: "<removed>"'],
  ['phone name', /(?<![A-Za-z])iPhone "[^\r\n]*"(?= \()/g, 'iPhone "<removed>"'],
  ['Wi-Fi network name', /(?<![A-Za-z])Wi-Fi "[^\r\n]*"(?=, channel| \()/g, 'Wi-Fi "<removed>"'],
  ['dialled number', /InitiateCall (?!redial \()[^\r\n]*? \(nbt_knob/g, 'InitiateCall <removed> (nbt_knob'],
  ['pairing identifier', /\bHostID [^ \t\r\n\v\f)]+/g, 'HostID <removed>'],
  ['pairing identifier',
    /(airplay: (?:new )?identity) [^ \t\r\n\v\f,]+(?:, key [0-9A-Fa-f]+\.*)?/g, '$1 <removed>'],
  ['dialled number', /(\[Cluster\] to the iPhone: dial) [^\r\n]*/g, '$1 <removed>'],
  ['dialled number', /(\[Cluster\] push on "dial) [^\r\n]*(?=" \()/g, '$1 <removed>'],
  ['rows of a telephone list', new RegExp(
    String.raw`(\[Cluster\] (?:recent calls|favourites|incoming call|dialling|call|call ended) \([^)\r\n]*\), ` +
    String.raw`list [0-9A-Fa-f]{2}: )[^\r\n]*(?=; focus [0-9])`, 'g'), '$1<removed>'],
  ['pairing identifier',
    /(pair-setup M5|pair-verify(?: done)?): iPhone [^ \t\r\n\v\f,]+/g, '$1: iPhone <removed>'],
  ['link-local network address',
    /(?<![0-9a-f:])fe80:[0-9a-f:]*[0-9a-f](?:%[0-9a-z]+)?/gi, 'fe80::<removed>'],
  ['serial number',
    /(?<![A-Za-z])(serial(?:[ _]?number)?|udid|imei)("?[ \t]*[:=][ \t]*"?)[^ \t\r\n\v\f",}]+/gi, '$1$2<removed>'],
  ['17 characters shaped like a vehicle number', new RegExp(
    '(?<![A-Za-z0-9])(?=[A-HJ-NPR-Z0-9]{0,16}[A-HJ-NPR-Z])(?=[A-HJ-NPR-Z0-9]{0,16}[0-9])' +
    '[A-HJ-NPR-Z0-9]{17}(?![A-Za-z0-9])', 'g'), '<17 characters removed>'],
  ['telephone number', /(?<![0-9A-Za-z])\+[0-9]{9,15}(?![0-9])/g, '<number removed>'],
];

function scrub(data) {
  const zeros = data.reduce((count, byte) => count + (byte === 0), 0);
  if (zeros > 4 && zeros * 100 > data.length) return { data, counts: null };
  let text = data.toString('latin1');
  const counts = {};
  for (const [name, pattern, replacement] of rules) {
    let count = 0;
    text = text.replace(pattern, (...match) => {
      count += 1;
      return replacement.replace(/\$(\d)/g, (_, group) => match[Number(group)]);
    });
    if (count) counts[name] = (counts[name] ?? 0) + count;
  }
  return { data: Buffer.from(text, 'latin1'), counts };
}

module.exports = { scrub };
