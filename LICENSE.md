# Licenses

This repository consists of parts under different licenses. [NOTICE.md](NOTICE.md) says which file is under which.

| Part | License |
|---|---|
| Everything that is not listed otherwise: the tree of Valentin Radu's fork (service, sound, controller and cluster lists, iDrive pages, build scripts, documentation), with the NBT-AAD parts by nanaisu and the files based on them | [PolyForm Noncommercial License 1.0.0](LICENSE-PolyForm-Noncommercial-1.0.0.md) |
| Valentin Radu's GPL parts: `nbt_decoder`, everything in `apps/android-auto-and-carplay/carplay/` except `launch/` and `knob/` (PolyForm), `nbt_reset`, the iDrive loader `libNbtAndroidAuto.so`, the bridge board's relay and Radxa setup in `apps/android-auto-and-carplay/tools/wireless-bridge/` and the other files listed in NOTICE.md | [GNU General Public License version 3](LICENSE-GPL-3.0.txt) (`GPL-3.0-only`), with his additional permissions in NOTICE.md |
| JayJay3071's files from his nbt-android-auto: the installer, `nbt_cluster`, the earlier sound path kept in source; this fork's Raspberry Pi 3 A+ bridge in `apps/android-auto-and-carplay/tools/wireless-bridge/raspberry-pi-3a-plus/` | GNU General Public License version 3 (`GPL-3.0-only`), with the additional permission in NOTICE.md |
| Kamil Bugla's myNBT-iD4-Apps parts: the Apps Manager in `manager/`, the apps in `apps/boost-and-torque/`, `apps/boost-sport/` and `apps/acceleration-timer/`, `platform/idrive/`, `platform/sport-page/`, `platform/sport-reader/` and their tools, listed in NOTICE.md | GNU General Public License version 3 (`GPL-3.0-only`) with an author attribution term and the additional permission in NOTICE.md; both diagnostic readers contain the PolyForm NBT-AAD client |
| Saira Condensed Bold and Medium | [SIL Open Font License 1.1](platform/sport-page/panel/fonts/OFL.txt) |

**Binary releases** of this fork (installer and payload): each program under the license of the files it is built
from, Valentin Radu's GPL programs (including the iDrive loader `libNbtAndroidAuto.so`, but not the plugin
`libNbtAndroidAutoMain.so` it loads), the installer, the Apps Manager and the apps' page libraries
(`libBoostAndTorque.so`, `libBoostSport.so`, `libAccelerationTimer.so`) under the GNU General Public
License version 3, the other programs under the PolyForm Noncommercial License 1.0.0, so a release as a whole may
only be used for noncommercial purposes. Valentin Radu's permission for binary releases was granted to JayJay3071 for his repository and does not
apply to this fork. Details: [NOTICE.md](NOTICE.md#binary-releases).
