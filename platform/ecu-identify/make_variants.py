# SPDX-License-Identifier: GPL-3.0-only
# list the car control unit variants of the diagnostic group table T_GRTB, to extend variants.json by hand
import json
import re
import sys
from pathlib import Path

# T_GRTB.PRG is stored byte-wise exclusive-ored with this constant
KEY = 0xF7
# the control units the identification reader scans, each with its group SGBD in T_GRTB
GROUPS = {'12': 'G_MOTOR', '18': 'G_EGS', '19': 'G_LMV', '29': 'G_DSC', '1C': 'G_ICMQL'}
ENGINE_CODES = [
    'N13', 'N18', 'N20', 'N26', 'N43', 'N45', 'N46', 'N47', 'N52', 'N53', 'N54', 'N55', 'N57', 'N63', 'N74',
    'S14', 'S55', 'S58', 'S63', 'S65', 'S68', 'B37', 'B38', 'B46', 'B47', 'B48', 'B57', 'B58',
]
ROW = re.compile(r'^([0-9A-F]{2}) ([0-9A-F]{6})$')


def strings(data):
    runs, current = [], bytearray()
    for byte in data:
        if 32 <= byte < 127:
            current.append(byte)
            continue
        if len(current) >= 3:
            runs.append(current.decode('ascii'))
        current = bytearray()
    if len(current) >= 3:
        runs.append(current.decode('ascii'))
    return runs


def engine(description):
    found = [code for code in ENGINE_CODES
             if re.search(r'(?<![A-Za-z0-9])' + code + r'(?![0-9])', description)]
    found.sort(key=description.find)
    return '/'.join(found)


# a row is the address/index string, then the variant SGBD, its group SGBD and the free-text description
def rows(runs):
    starts = [i for i, text in enumerate(runs) if ROW.match(text)]
    for position, start in enumerate(starts):
        addr, index = ROW.match(runs[start]).groups()
        group = runs[start + 2] if start + 2 < len(runs) else ''
        if GROUPS.get(addr) != group:
            continue
        end = starts[position + 1] if position + 1 < len(starts) else len(runs)
        sgbd = runs[start + 1]
        entry = {'ecu': addr, 'index': index, 'table': sgbd, 'name': sgbd}
        code = engine(' '.join(runs[start + 3:end]))
        if code:
            entry['engine'] = code
        yield entry


def main():
    source = Path(sys.argv[1] if len(sys.argv) > 1 else '.')
    table = source / 'T_GRTB.PRG' if source.is_dir() else source
    data = bytes(byte ^ KEY for byte in table.read_bytes())
    for entry in rows(strings(data)):
        print(json.dumps(entry))


if __name__ == '__main__':
    main()
