# NBT-iD4-Plugins

Custom user interfaces for the BMW NBT head unit (iDrive 4), running on the head unit itself, without a phone.

Each plugin adds its own page to the iDrive menu: its own layout, images and texts, driven by the controller like
any stock page, and filled with live data from the car. The first plugin shows boost pressure and engine torque on
two dials.

## How a plugin works

| Part | Where it runs | What it does |
|---|---|---|
| **Page** | inside iDrive (`HmiMain3D`), as a shared library | registers the page with the HMI framework, reacts to focus, swaps images and texts in the page's models |
| **Layout and art** | built on the PC | the page's XML and manifest, generated images (dials, needles) and texts in every language |
| **Reader** | a separate process on the head unit | reads values from the car, for example engine data over the MOST diagnostic tunnel, and writes them to small records in `/fs/ram3` |
| **Installer** | on the PC, over SSH | checks that the head unit exports every function the page needs, copies the files, registers the page |

The page only reads records, so a failing reader cannot take iDrive down with it. The reader asks the car only while
the page is on screen.

Every page has a startup guard: if the head unit does not stay up for two minutes after iDrive loads the page, the
next start disables it. `disable_aacp.txt` on a USB stick in either port keeps it from loading.

## Plugins

| Plugin | Page | Data |
|---|---|---|
| [boost-and-torque](plugins/boost-and-torque/) | **Multimedia > Boost**, two dials: boost in bar, torque in Nm | boost from the DME over MOST (DIDs 4205 and 4201), torque from CDS through [NBT-CarPlay](https://github.com/Kammelleon/NBT-CarPlay) |

## Repository

```
plugins/<name>/     one folder per plugin: page/, reader/, installer/, its README
core/contract/      names of the RAM records shared by pages and readers
platform/most-dsi/  MOST and DSI client used by readers
installer/          base installer the plugin installers build on
tools/build/        QNX toolchain lookup
```

## What you need

- An NBT head unit with SSH access.
- The QNX SDP 6.5.0 on the PC, for `qcc` and `ntox86-g++`.
- The head unit's `libAppFramework.A.so` and `libCoreFramework.A.so`, copied from your own head unit into
  `local/hmi-libs/`. They are not part of this repository.
- Python 3 with Pillow (images) and Paramiko 3.x (installer).

Each plugin's README says how to build, test and install it.

## License

The project is under the GNU General Public License version 3 with an author attribution term: every copy and every
work based on it must keep "Based on NBT-iD4-Plugins by Kamil Bugla (Kammelleon), https://github.com/Kammelleon".
The MOST and DSI client and the framework declarations come from other projects and stay under the PolyForm
Noncommercial License 1.0.0, so the built programs may only be used for noncommercial purposes. See
[LICENSE.md](LICENSE.md) and [NOTICE.md](NOTICE.md).

BMW, iDrive and NBT are trademarks of BMW AG. This project is not affiliated with or endorsed by BMW.
