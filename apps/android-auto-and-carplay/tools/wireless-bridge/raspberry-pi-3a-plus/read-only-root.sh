#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
#
# Puts the card under a RAM overlay so a power cut cannot damage it (on), or takes the overlay away (off).
#   sudo bash read-only-root.sh on|off
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")"
grep -aq 'Raspberry Pi 3 Model A Plus' /proc/device-tree/model
BOOT_RO='/boot/firmware.*defaults,ro'

on() {
    if [ "$(findmnt -no FSTYPE /)" = overlay ]; then
        echo 'The root is already read-only.'
        exit 0
    fi
    command -v rsync >/dev/null
    install -m 755 nbt-bt-persist.sh /usr/local/sbin/
    install -m 644 nbt-bt-persist.service nbt-bt-persist.timer /etc/systemd/system/
    install -d /etc/systemd/journald.conf.d
    printf '[Journal]\nStorage=volatile\nRuntimeMaxUse=16M\n' > /etc/systemd/journald.conf.d/90-nbt-volatile.conf
    systemctl daemon-reload
    systemctl enable --quiet nbt-bt-persist.timer
    # the package rebuilds all three initramfs images, about 20 minutes on this Pi
    dpkg -s overlayroot >/dev/null 2>&1 || apt-get install -y overlayroot
    # overlayroot leaves the FAT boot partition alone, so fstab mounts it read-only
    grep -q "$BOOT_RO" /etc/fstab || raspi-config nonint enable_bootro
    raspi-config nonint enable_overlayfs
}

off() {
    raspi-config nonint disable_overlayfs
    if [ "$(findmnt -no FSTYPE /)" != overlay ]; then
        raspi-config nonint disable_bootro
        return
    fi
    # /etc/fstab is the overlay's copy; the card's own is in the lower root, rewritten in place to keep its inode
    local fstab=/media/root-ro/etc/fstab content
    grep -q "$BOOT_RO" "$fstab" || return 0
    content=$(sed 's#\(/boot/firmware.*defaults\),ro#\1#' "$fstab")
    mount -o remount,rw /media/root-ro
    printf '%s\n' "$content" > "$fstab"
    sync
    echo 2 > /proc/sys/vm/drop_caches
    mount -o remount,ro /media/root-ro
}

case "${1:-}" in
    on|off) "$1" ;;
    *) echo 'Usage: sudo bash read-only-root.sh on|off' >&2; exit 2 ;;
esac
sync
echo 'Reboot to apply.'
