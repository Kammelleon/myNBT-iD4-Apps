# Wireless CarPlay bridge board

A small Linux board on the NBT's USB port takes the iPhone's Bluetooth and Wi-Fi, so CarPlay runs without a cable. How a
session goes, and the same bridge on a Radxa ZERO 3W, are in
[valinet's guide](https://github.com/valinet/nbt-aacp/blob/main/docs/WIRELESS-BRIDGE.md).

| Folder | What is in it |
|---|---|
| [common/](common/) | the relay `nbt-bridge.py` and its two services |
| [raspberry-pi-3a-plus/](raspberry-pi-3a-plus/) | Raspberry Pi 3 A+: install, USB gadget, Bluetooth, home / car mode ([guide](raspberry-pi-3a-plus/README.md)) |

Copy both folders to the board, side by side, with LF line ends. The installer takes the shared files from `../common`.
