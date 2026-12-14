#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
#
# Sets your own passphrase for the bridge's NBT-CarPlay access point, so any phone you give it to can join and use
# AirPlay Screen Cloning with the six-digit code the NBT shows. The paired iPhone gets the new passphrase from the
# bridge at its next wireless CarPlay start. Run it after install.sh, on bench power, from this folder:
#   sudo bash set-wifi-password.sh
# The passphrase is asked for twice and never passed on the command line, so it stays out of the shell history.
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")"
if [ "$(id -u)" != 0 ]; then
    echo 'Run it with sudo.' >&2
    exit 1
fi
if [ "$(findmnt -no FSTYPE /)" = overlay ]; then
    echo 'The root is read-only: run read-only-root.sh off and reboot first.' >&2
    exit 1
fi
if [ ! -f /etc/nbt-bridge.conf ]; then
    echo 'No /etc/nbt-bridge.conf: run install.sh first.' >&2
    exit 1
fi
read -rs -p 'New Wi-Fi passphrase (8 to 63 characters): ' first
echo
read -rs -p 'The same passphrase again: ' second
echo
if [ "$first" != "$second" ]; then
    echo 'The two entries differ; nothing changed.' >&2
    exit 1
fi
# printable ASCII only, without spaces at either end: the relay trims each line of the config file
NBT_PSK="$first" python3 - <<'EOF'
import os
import re
import tempfile

psk = os.environ['NBT_PSK']
if not 8 <= len(psk) <= 63 or not re.fullmatch(r'[\x20-\x7e]+', psk) or psk != psk.strip():
    raise SystemExit('Use 8 to 63 letters, digits or symbols, without spaces at the start or end.')
path = '/etc/nbt-bridge.conf'
with open(path) as f:
    lines = f.read().splitlines()
keys = [line.partition('=')[0].strip() for line in lines]
if keys.count('PSK') != 1:
    raise SystemExit('Expected exactly one PSK line in ' + path + '.')
lines[keys.index('PSK')] = 'PSK=' + psk
handle, temporary = tempfile.mkstemp(dir='/etc', prefix='.nbt-bridge.')
with os.fdopen(handle, 'w') as f:
    f.write('\n'.join(lines) + '\n')
    f.flush()
    os.fsync(f.fileno())
os.chmod(temporary, 0o600)
os.replace(temporary, path)
EOF
python3 ./nbt-ap-profile.py
sync
echo 'Passphrase saved. Reboot the Pi; the NBT-CarPlay network uses it from then on.'
