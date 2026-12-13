# Android Auto and CarPlay

Wired Android Auto and Apple CarPlay on the original NBT. The Apps Manager installs both as one phone package: plug
in an Android phone or an iPhone and the matching projection starts.

- [android-auto/](android-auto/README.md): the Android Auto session, its launcher and the code taken from NBT-AAD.
- [carplay/](carplay/README.md): `nbt_carplay`, the CarPlay link, AirPlay screen and audio, calls and the knob.
- `runtime/`: the programs on the head unit that both use: the supervisor, decoder, iDrive page, knob, cluster, reset
  and the boot scripts.
- `core/`: the headers and modules those programs share, with the list of state files in `core/contract/`.

Licensing: [LICENSE.md](LICENSE.md).
