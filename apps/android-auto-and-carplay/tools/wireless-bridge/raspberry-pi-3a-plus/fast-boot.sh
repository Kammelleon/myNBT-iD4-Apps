#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
#
# Turns off the Raspberry Pi OS services the bridge does not use, so the Pi starts faster in the car.
#   sudo bash fast-boot.sh
set -euo pipefail
export LC_ALL=C
grep -aq 'Raspberry Pi 3 Model A Plus' /proc/device-tree/model
if [ "$(findmnt -no FSTYPE /)" = overlay ]; then
    echo 'The root is read-only: run read-only-root.sh off and reboot first.' >&2
    exit 1
fi

touch /etc/cloud/cloud-init.disabled
units=(
    NetworkManager-wait-online.service lightdm.service accounts-daemon.service udisks2.service
    cups.service cups.path cups.socket wayvnc-control.service glamor-test.service rp1-test.service
    rpi-eeprom-update.service nfs-blkmap.service nfs-client.target rpcbind.service rpcbind.socket
    e2scrub_reap.service e2scrub_all.timer fstrim.timer apt-daily.timer apt-daily-upgrade.timer
    man-db.timer dpkg-db-backup.timer
)
for unit in "${units[@]}"; do
    if systemctl cat "$unit" >/dev/null 2>&1; then
        systemctl disable --now --quiet "$unit"
    fi
done

# swap only in RAM: the swap file on the card is resized at every start
install -d /etc/rpi/swap.conf.d
printf '[Main]\nMechanism=zram\n' > /etc/rpi/swap.conf.d/90-nbt-zram-only.conf
if grep -qw splash /boot/firmware/cmdline.txt; then
    sed -i -E 's/ splash( |$)/\1/' /boot/firmware/cmdline.txt
fi
sync
echo 'Reboot to start without them.'
