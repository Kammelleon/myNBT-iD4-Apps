# Android Auto and CarPlay

Wired Android Auto and Apple CarPlay on the original NBT. The Apps Manager installs both as one phone package: plug
in an Android phone or an iPhone and the matching projection starts.

Optional [AirPlay Screen Cloning](tools/wireless-bridge/raspberry-pi-3a-plus/mirror/README.md) requires the
Wireless Raspberry Pi 3 A+ board. It mirrors iPhone video and sound through the car while parked.

- [android-auto/](android-auto/README.md): the Android Auto session, its launcher and the code taken from NBT-AAD.
- [carplay/](carplay/README.md): `nbt_carplay`, the CarPlay link, AirPlay screen and audio, calls and the knob.
- `runtime/`: the programs on the head unit that both use: the supervisor, decoder, iDrive page, knob, cluster, reset
  and the boot scripts.
- `core/`: the headers and modules those programs share, with the list of state files in `core/contract/`.
- [python-installer/](python-installer/README.md): the older installer for Windows, macOS and Linux and
  `make_payload.py`, which collects the phone package.
- `third_party/ffmpeg-config/`: FFmpeg's configuration for `nbt_decoder`.
- `config/ssh_config.example`: the SSH settings of the old QNX build VM.
- `tools/`: `build/` (the QNX build of every program of the phone package), `car/` (diagnostic programs and scripts
  for the head unit), `emulator/` (the BMW NBT Emulator with the phone package), `setup/` (laptop and QNX VM setup)
  and [wireless-bridge/](tools/wireless-bridge/README.md) (the wireless CarPlay bridge boards).

Build the phone package with `python apps/android-auto-and-carplay/tools/build/build_all.py`. `setup-laptop.cmd`
prepares a Windows laptop for the old QNX build VM, `build.cmd` and the `Makefile` build its toolchain smoke test.
Licensing: [LICENSE.md](LICENSE.md).
