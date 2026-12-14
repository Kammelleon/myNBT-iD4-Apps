#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# optional receiver for the wireless Pi board
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")"
umask 077
dir=/opt/nbt-mirror
key=/var/lib/nbt-pi/mirror.key
if [ "$EUID" -ne 0 ]; then echo 'Run with sudo.' >&2; exit 1; fi
if [ "$(findmnt -no FSTYPE /)" = overlay ]; then
    echo 'Read-only root. Disable it and restart the Pi first.' >&2
    exit 1
fi
grep -aq 'Raspberry Pi 3 Model A Plus' /proc/device-tree/model
test "$(dpkg --print-architecture)" = armhf
test "$(cat /sys/class/udc/3f980000.usb/state)" = 'not attached'
test -f /var/lib/nbt-pi/home.uuid
if systemctl is-active --quiet nbt-bridge.service; then echo 'Use bench power.' >&2; exit 1; fi
case "${1:-on}" in
    off) systemctl disable --now nbt-mirror.service; exit ;;
    on) ;;
    *) echo 'Usage: sudo bash install-mirror.sh [on|off]' >&2; exit 2 ;;
esac
test -e /dev/video11
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT
base=https://deb.debian.org/debian/pool/main
fetch() {
    curl -fsSL --retry 2 --max-time 90 "$1" -o "$stage/package.deb"
    printf '%s  %s\n' "$2" "$stage/package.deb" | sha256sum -c -
    dpkg-deb -x "$stage/package.deb" "$stage"
}
fetch "$base/u/uxplay/uxplay_1.73.7-1+b1_armhf.deb" \
    1dbc3858572e3172f9c3b2e87cd7fd6d2dc7553b95ebdef72aeacf2c0e948c57
fetch "$base/libp/libplist/libplist-2.0-12_2.8.1-1_armhf.deb" \
    9de933e11d0713bd23dcdbfb0482fd6ff4deccf4640f307fe794026cca858e8a
(cd "$stage" && apt-get download libavahi-compat-libdnssd1 && dpkg-deb -x libavahi-compat*.deb .)
libs=usr/lib/arm-linux-gnueabihf
LD_LIBRARY_PATH="$stage/$libs" "$stage/usr/bin/uxplay" -v
python3 -B -c 'import sys; sys.path.insert(0,"mirror"); from receiver import Receiver; Receiver().close()'
if systemctl is-active --quiet nbt-mirror.service; then systemctl stop nbt-mirror.service; fi
install -d -m 755 "$dir" "$dir/usr/bin" "$dir/$libs"
install -m 755 "$stage/usr/bin/uxplay" "$dir/usr/bin/"
cp -a "$stage/$libs"/lib*.so* "$dir/$libs/"
install -m 644 mirror/{link,mirror,receiver,sound,video}.py "$dir/"
install -m 755 nbt-pi-mode.sh /usr/local/sbin/
install -m 644 nbt-mirror.service /etc/systemd/system/
if [ ! -s "$key" ]; then python3 -c 'import secrets; print(secrets.token_hex(16))' > "$key"; fi
chmod 600 "$key"
systemctl daemon-reload
systemctl enable --now nbt-mirror.service
echo 'Board code for Apps Manager. Keep it private.'
cat "$key"
echo 'Restart the Pi to reload the mode watcher.'
