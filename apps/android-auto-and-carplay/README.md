# Android Auto and CarPlay

Android Auto and Apple CarPlay on the original NBT, by Valentin Radu:
[valinet/nbt-aacp](https://github.com/valinet/nbt-aacp). This repository holds no copy of it. The Apps Manager installs
it from that project's GitHub releases.

- **Versions:** the Manager lists the last ten releases and says when a newer one than yours is out. Nothing is
  installed until you press **Install** or **Update**.
- **Download:** the package comes from the project's own releases and has to match the SHA-256 checksum GitHub publishes
  for it. **Download for later** keeps it on the PC, so you can install it in the car without the internet.
- **Going back:** pick an older version in the list and press **Install selected version**.
- **Slots:** the head unit keeps two copies of the package. With the head unit connected, the Manager shows what each slot
  holds and lets you choose where the install goes. The slot in use cannot be chosen; the new one starts with the next
  restart. **Start from this slot** picks the one the head unit
  starts after a restart. **Uninstall** in a slot deletes only that version; **Uninstall completely** deletes both.
  A version that failed to start is marked; installing into its slot repairs it.
- **Without a cable:** the Wi-Fi files of newer packages are installed too. How to use them is described by the project.
  After an update from 2026.12.14.48 or older, tick your phone once: hold **BACK**, press **OPTION**, then **Settings >
  Connections**.
- **Left out:** the project's own way to start without coding (`/var/opt/sys/srm.cfg` and its library), because it reaches
  into BMW's process manager. An app installed that way is removed with the project's own installer.
- **Problems in the app itself** belong to [its project](https://github.com/valinet/nbt-aacp/discussions); problems
  with downloading or installing it belong here.

| Folder | What is in it |
|---|---|
| `app.json` | the app's card in the Manager, with the repository and the file its releases come from |
| `installer/` | connects the card to the installer in `manager/src/nbt/phone/` |
| [tools/wireless-bridge/](tools/wireless-bridge/README.md) | a Raspberry Pi 3 A+ as the bridge board for wireless CarPlay |

`releases` in `app.json` names the repository and how the file's name ends. The package has to be in the `slots` format
of that project's installer (`payload/manifest.json`); the Manager refuses any other.

Licensing: [LICENSE.md](LICENSE.md).
