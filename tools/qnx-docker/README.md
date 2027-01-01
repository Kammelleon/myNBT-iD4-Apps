<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- how to compile the QNX payload on macOS with the official SDP ISO -->

# QNX SDP 6.5.0 on macOS

The NBT apps need the proprietary QNX Software Development Platform 6.5.0 for **x86**.
macOS has no native host for that SDP. This folder builds a Linux `linux/386` container from the
official ISO with [tom-pryor/qnx650-docker](https://github.com/tom-pryor/qnx650-docker) and runs
`tools/build/build_manager_payload.py` inside it.

## Needs

1. Docker Desktop (with `linux/386` / IA32 emulation)
2. The official SDP 6.5.0 media with `qnx_linux_setup.jar`
3. A QNX licence key for that SDP
4. `local/hmi-libs/libAppFramework.A.so` and `libCoreFramework.A.so` copied from your NBT

The ISO, key and libraries stay on your machine. They are not part of this repository.

## Build the payload

```sh
git clone --depth 1 https://github.com/tom-pryor/qnx650-docker.git tools/qnx-docker/qnx650-docker
NBT_QNX_ISO=/path/to/iso-folder NBT_QNX_KEY=XXXX-XXXX-XXXX-XXXX-XXXX \
  tools/qnx-docker/build_payload.sh
```

`NBT_QNX_ISO` is the folder that contains `qnx_linux_setup.jar` (a mounted ISO is fine).
The script creates `local/qnxconfig/license` with QNX's own licence library, builds the image once,
then stages `build/payload`.

## Package the Mac Apps Manager

With a clean `apps/` and `platform/` tree and a fresh payload:

```sh
npm ci
npm run dist:mac
```

The `.dmg` lands in `build/installer/`.
