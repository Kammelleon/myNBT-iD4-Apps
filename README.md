# NBT iD4 Plugins

[![Latest release](https://img.shields.io/github/v/release/Kammelleon/NBT-iD4-Plugins?label=release&include_prereleases)](https://github.com/Kammelleon/NBT-iD4-Plugins/releases)
[![License](https://img.shields.io/badge/license-GPL--3.0%20%2B%20attribution-blue)](#credits-and-license)
[![Head unit](https://img.shields.io/badge/BMW-NBT%20%C2%B7%20iDrive%204-0066b1)](#requirements)
[![Platform](https://img.shields.io/badge/QNX-6.5%20x86-555)](#building)

Custom pages for the original BMW NBT head unit (iDrive 4, F-series 2013–2016), running on the head unit itself,
without a phone. Each plugin adds its own page to the iDrive menu, with its own layout, graphics and texts, driven by
the iDrive controller like any stock page and filled with live data from the car.

<img src="docs/images/boost-and-torque.png" width="760" alt="Boost and Torque page on the NBT screen: 1.28 bar and 520 Nm">

<sub>The Boost and Torque page in iDrive's own HMI (shown here in the NBT emulator).</sub>

[![Plugins](https://img.shields.io/badge/Plugins-2ea44f?style=for-the-badge&logo=bmw&logoColor=white)](#plugins)
[![Install](https://img.shields.io/badge/Install-0969da?style=for-the-badge&logo=githubactions&logoColor=white)](#install)
[![Make your own](https://img.shields.io/badge/Make%20your%20own-8250df?style=for-the-badge&logo=readme&logoColor=white)](#make-your-own-page)
[![Troubleshooting](https://img.shields.io/badge/Troubleshooting-bf8700?style=for-the-badge&logo=stackoverflow&logoColor=white)](#troubleshooting)
[![Report a problem](https://img.shields.io/badge/Report%20a%20problem-cf222e?style=for-the-badge&logo=github&logoColor=white)](../../issues/new)

## Features

| | |
|---|---|
| **Own look** | Any layout, dials, needles, images and texts, in 11 iDrive languages |
| **Stock controls** | Opens from the iDrive menu, works with the controller, <kbd>BACK</kbd> and <kbd>MENU</kbd> as usual |
| **Live car data** | Engine values over the MOST diagnostic tunnel (DIDs, like ISTA reads them) and CDS values from iDrive |
| **Light on the head unit** | The data is read only while the page is on screen, in a separate process |
| **Startup guard** | A page that does not survive two minutes after loading is not loaded again: no boot loops |
| **Installs on its own** | Each plugin has its own installer and its own folder; the stock iDrive files stay untouched |

## Plugins

| Plugin | Where | What it shows | Data |
|---|---|---|---|
| [**Boost and Torque**](plugins/boost-and-torque/) | **Multimedia > Boost** | Two dials: boost in bar (0 to 2.0) and engine torque in Nm (0 to 640) | Boost from the DME over MOST (DIDs 4205 and 4201); torque from CDS `engine.torque` through [NBT-CarPlay](https://github.com/Kammelleon/NBT-CarPlay) |

More pages are planned on the same base: other engine values, temperatures, pressures.

## Install

> [!CAUTION]
> Only for the original NBT (iDrive 4). **Not** for CIC (iDrive 3), NBT Evo (iDrive 5 and 6) or EntryNav.

> [!WARNING]
> Experimental software that runs inside the head unit's iDrive. Installing or using it may cause unexpected
> restarts or loss of other functions. Read the [disclaimer](#disclaimer) before you start.

### Requirements

- [ ] **BMW with the original NBT** (shows up as **HU_NBT** in coding tools).
- [ ] **SSH root access to the NBT**, unlocked once (for example with a feature code, or through the debug serial port).
- [ ] **An ENET cable** from the laptop to the OBD port, with the ignition on. The NBT is normally at `169.254.199.99`.
- [ ] **Python 3** with [Paramiko](https://www.paramiko.org/) 3.x on the laptop.
- [ ] **For the torque dial:** [NBT-CarPlay](https://github.com/Kammelleon/NBT-CarPlay) installed; its iDrive plugin
  passes the engine torque on. Without it the torque dial shows `--`.

### Steps

1. **Get the plugin files:** build them as in [Building](#building). Put the page's `payload/` and the reader's
   `nbt_boost` together in `plugins/boost-and-torque/installer/payload/`.
2. **Check** that your head unit has everything the page needs. Nothing is written yet:

   ```powershell
   python plugins/boost-and-torque/installer/boost_and_torque_installer.py check
   ```

3. **Install.** It asks for the NBT's root password:

   ```powershell
   python plugins/boost-and-torque/installer/boost_and_torque_installer.py install
   ```

4. **Restart the head unit.** iDrive loads the page on the next start.
   - On that first start the page checks itself for **2 minutes**. Don't turn off the ignition until then. If the
     head unit restarts sooner, the page is not loaded again until you install it once more.

**Removing:** run the installer with `uninstall`, then restart the head unit.

## Usage

Open **MENU → Multimedia → Boost**. The dials move as soon as the page is on screen; leave it with <kbd>BACK</kbd> or
<kbd>MENU</kbd> as on any iDrive page.

| Dial | Range | Step of the needle |
|---|---|---|
| **Boost (bar)** | 0 to 2.0 bar | 0.05 bar |
| **Torque (Nm)** | 0 to 640 Nm | 16 Nm |

The number in the middle is the exact value; the needle moves in the steps above. A dial shows `--` and rests at zero
when its value is missing or older than two seconds.

**Refresh rate** (`speed`), set with the installer and used the next time the page opens:

| Setting | Refreshes | Command |
|---|---|---|
| Slow | every 250 ms | `boost_and_torque_installer.py speed slow` |
| Normal (default) | every 150 ms | `boost_and_torque_installer.py speed normal` |
| Fast | every 100 ms | `boost_and_torque_installer.py speed fast` |

Other installer commands: `status` (records, guard markers, speed, last log lines), `logs --output <folder>`,
`boost-once` and `boost-run --seconds N` (read the boost by hand). Details:
[plugins/boost-and-torque/README.md](plugins/boost-and-torque/README.md).

## Troubleshooting

**Boost is not in the Multimedia menu.** The startup guard may have turned the page off after an early restart, or a
`disable_aacp.txt` file is on a USB stick in the car. Run `status` to see the guard markers, then `install` again.

**The boost dial shows `--`.** The reader gets no answer from the engine. Run `boost-once` and look at its output, or
save the logs with `logs --output <folder>`.

**The torque dial shows `--`.** NBT-CarPlay is not installed, or not started yet.

## Make your own page

Every plugin is a folder in `plugins/` with the same parts:

| Part | Where it runs | What it does |
|---|---|---|
| **Page** (`page/`) | inside iDrive (`HmiMain3D`), as a shared library | registers the page with iDrive's HMI framework, reacts to focus, swaps images and texts in the page's models |
| **Layout and art** (`page/layout.py`, `page/art.py`) | on the PC, at build time | the page's XML and manifest, generated images and the texts in every language |
| **Reader** (`reader/`) | on the head unit, as a separate process | reads values from the car and writes them to small records in `/fs/ram3` |
| **Installer** (`installer/`) | on the PC, over SSH | checks the head unit's framework, copies the files, arms the startup guard |

The page only reads records, so a failing reader cannot take iDrive down with it, and the reader asks the car only
while the page is on screen. [Boost and Torque](plugins/boost-and-torque/README.md) describes each part in detail and
is the template for new pages.

```
plugins/<name>/     one folder per plugin: page/, reader/, installer/, its README
core/contract/      names of the RAM records shared by pages and readers
platform/most-dsi/  MOST and DSI client used by readers
installer/          base installer the plugin installers build on
tools/build/        QNX toolchain lookup
```

## Building

You need the QNX SDP 6.5.0 (`qcc`, `ntox86-g++`), Python 3 with Pillow, and the head unit's `libAppFramework.A.so` and
`libCoreFramework.A.so` copied from your own NBT into `local/hmi-libs/` (they are not part of this repository).

```powershell
cd plugins/boost-and-torque
python page/build.py --fw ../../local/hmi-libs --out ../../build/boost-and-torque/page
python -B reader/build.py
```

Host tests and the installer test: [plugins/boost-and-torque/README.md](plugins/boost-and-torque/README.md#host-tests).

## Credits and license

- Created by **Kamil Bugla** ([Kammelleon](https://github.com/Kammelleon)).
- The MOST and DSI client comes from **NBT-AAD** by nanaisu
  ([Sq00ky/Supra-iDrive6-Android-Auto](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)).
- The base installer and the toolchain lookup come from [NBT-CarPlay](https://github.com/Kammelleon/NBT-CarPlay), built
  on [valinet/nbt-aacp](https://github.com/valinet/nbt-aacp) and
  [JayJay3071/nbt-android-auto](https://github.com/JayJay3071/nbt-android-auto).

Licensed under the [GNU GPL version 3](LICENSE-GPL-3.0.txt) with an **author attribution** term: every copy and every
work based on it must keep

> Based on NBT-iD4-Plugins by Kamil Bugla (Kammelleon), https://github.com/Kammelleon

The MOST and DSI client and the framework declarations stay under the
[PolyForm Noncommercial License 1.0.0](LICENSE-PolyForm-Noncommercial-1.0.0.md), so the built programs may only be used
for noncommercial purposes. Which file is under which license: [LICENSE.md](LICENSE.md) and [NOTICE.md](NOTICE.md).

Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)

## Disclaimer

**Unofficial, experimental hobby project.** It is not affiliated with, authorised by or endorsed by BMW AG or Harman.
BMW, iDrive and NBT are trademarks of their owners and are named only to say which systems the project works with.

**No warranty.** The software is provided "as is", without warranty of any kind. It runs inside the head unit's
iDrive and may cause restarts, loss of functions or, in the worst case, a head unit that needs specialist repair.
Installing and using it is at your own risk. Keep your eyes on the road: don't operate the head unit in a way that
distracts you from driving.
