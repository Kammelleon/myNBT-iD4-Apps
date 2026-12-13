#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
#
# Copies changed Bluetooth pairings from RAM to the card while the root is read-only (read-only-root.sh).
set -eu
LOWER=/media/root-ro
DIR=${NBT_PERSIST_DIR:-/var/lib/bluetooth}
# no times: bluetoothd touches its files at every start; --inplace: a replaced file stays held by the overlay
# and the card cannot go back to read-only
OPTS="-rlpgoD -c --inplace --delete --exclude=cache/"

back_to_ro() {
    sync
    for attempt in 1 2 3 4 5; do
        # deleted files stay busy until the overlay's cache is dropped
        echo 2 > /proc/sys/vm/drop_caches
        mount -o remount,ro "$LOWER" 2>/dev/null && return 0
        sleep 1
    done
    logger -t nbt-bt-persist "card still writable, trying again on the next run"
    return 1
}

mountpoint -q "$LOWER" || exit 0
case "$(findmnt -no OPTIONS "$LOWER")" in
    rw*) back_to_ro || true ;;
esac
[ -d "$DIR" ] || exit 0

changes=$(rsync $OPTS --dry-run --itemize-changes "$DIR/" "$LOWER$DIR/")
[ -n "$changes" ] || exit 0
mount -o remount,rw "$LOWER"
trap back_to_ro EXIT
rsync $OPTS "$DIR/" "$LOWER$DIR/"
logger -t nbt-bt-persist "saved: $(echo "$changes" | tr '\n' ' ')"
