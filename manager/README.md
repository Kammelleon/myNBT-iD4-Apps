# myNBT – iDrive 4 Apps

[![Latest release](https://img.shields.io/github/v/release/Kammelleon/myNBT-iD4-Apps?label=release&include_prereleases)](https://github.com/Kammelleon/myNBT-iD4-Apps/releases)
[![License](https://img.shields.io/badge/license-GPL--3.0%20%2B%20attribution-blue)](#credits-and-license)
[![Head unit](https://img.shields.io/badge/BMW-NBT%20%C2%B7%20iDrive%204-0066b1)](#requirements)
[![Platform](https://img.shields.io/badge/QNX-6.5%20x86-555)](#building)

Custom pages for the original BMW NBT head unit (iDrive 4, F-series 2013–2016), running on the head unit itself,
without a phone. Each app adds its own page to the iDrive menu, with its own layout, graphics and texts, driven by
the iDrive controller like any stock page and filled with live data from the car.

<img src="../docs/images/boost-and-torque.png" width="760" alt="Boost and Torque page on the NBT screen: 1.28 bar and 520 Nm">

<sub>The Boost and Torque page in iDrive's own HMI (shown here in the NBT emulator). All apps:
[Available apps](#available-apps).</sub>

[![Apps](https://img.shields.io/badge/Apps-0969da?style=for-the-badge&logo=bmw&logoColor=white)](#available-apps)
[![Install](https://img.shields.io/badge/Install-2ea44f?style=for-the-badge&logo=githubactions&logoColor=white)](#install)
[![Make your own](https://img.shields.io/badge/Make%20your%20own-8250df?style=for-the-badge&logo=readme&logoColor=white)](#make-your-own-page)
[![Troubleshooting](https://img.shields.io/badge/Troubleshooting-bf8700?style=for-the-badge&logo=stackoverflow&logoColor=white)](#troubleshooting)
[![Report a problem](https://img.shields.io/badge/Report%20a%20problem-cf222e?style=for-the-badge&logo=github&logoColor=white)](../../../issues/new)

## Features

| | |
|---|---|
| **Own look** | Any layout, dials, needles, images and texts, in 11 iDrive languages |
| **Stock controls** | Opens from the iDrive menu, works with the controller, <kbd>BACK</kbd> and <kbd>MENU</kbd> as usual |
| **Live car data** | Engine values over the MOST diagnostic tunnel (DIDs, like ISTA reads them) and CDS values from iDrive |
| **Light on the head unit** | Pages use CDS directly and refresh their gauges only while visible. Boost uses a separate reader |
| **Startup guard** | A page that does not survive two minutes after loading is not loaded again: no boot loops |
| **One app to manage them** | myNBT Apps Manager finds the head unit, installs, updates and removes packages in their own folders |

## Available apps

| App | Where | What it shows | Data |
|---|---|---|---|
| [**Boost and Torque**](#boost-and-torque) | **Multimedia > Boost** | Two dials: boost in bar (0 to 2.0) and engine torque in Nm (0 to 640) | Boost from the DME over MOST (DIDs 4205 and 4201); torque from CDS `engine.torque` |
| [**Performance**](#performance) | **Multimedia > Performance** | N55 RPM, speed, torque, coolant and oil | CDS |
| [**Acceleration Timer**](#acceleration-timer) | **Multimedia > Acceleration** | 0–100, 100–200 and 80–120 km/h times with last and best results | Road speed from CDS |
| [**Trip and Fuel**](../apps/trip-and-fuel/README.md) | **Multimedia > Trip and Fuel** | Consumption, range, tank, trip averages, odometer, temperatures and battery charge | CDS |
| [**G-Force**](../apps/g-force/README.md) | **Multimedia > G-Force** | Lateral and longitudinal g with peaks, throttle, steering and brake | CDS |

### Boost and Torque

<img src="../docs/images/boost-and-torque.png" width="760" alt="Boost and Torque page: 1.28 bar boost and 520 Nm torque">

Boost pressure in bar on the left dial, engine torque in Nm on the right. The dials move with the car's values a few
times a second while the page is on screen. Details: [apps/boost-and-torque](../apps/boost-and-torque/README.md).

### Performance

<img src="../docs/images/performance-boost.png" width="760" alt="Performance Dashboard page in iDrive with coolant and oil on the right">

The preview illustrates the instruments. iDrive supplies the page background, header and flag toolbar.
The default scales cover 8000 RPM and 600 Nm. See the [app guide](../apps/boost-sport/README.md)
for scale settings, startup protection and unverified hardware behavior.

### Acceleration Timer

<img src="../docs/images/acceleration-timer.png" width="760" alt="Acceleration page in iDrive with a timed run, the speed trace and last and best times">

Stop until the page reads **READY**, then accelerate: the page times 0–100, 100–200 and 80–120 km/h and keeps the
last and best time of each while the head unit runs. It installs separately from Performance; both can be
installed together. See the
[app guide](../apps/acceleration-timer/README.md) for timing accuracy and limits.

### Android Auto and CarPlay

One app installs both: Android Auto starts with an Android phone, CarPlay with an iPhone, both over USB. Use the
Apps Manager or the
[older Python installer](../apps/android-auto-and-carplay/python-installer/README.md).

## myNBT Apps Manager

<img src="../docs/images/apps-manager.png" width="760" alt="myNBT Apps Manager start screen with the connection form and the apps">

A small Windows app that installs, updates and removes the apps on the head unit over the ENET cable. It runs without
installing.

- **Finds the head unit:** the magnifier in the address field searches the ENET network (169.254.x.x) on SSH ports
  22 and 31. With several network ports on the PC, pick the one the cable is in, or leave it on **Automatic**.
- **Shows each app** with a picture of its page, whether it is installed, and **Install**, **Update** or **Uninstall**.
- **Checks before it writes:** it makes sure the head unit has everything the app needs, copies the files, reads them
  back and arms the [startup guard](#features). Nothing is written until you tick the two boxes of the note.
- **Says what went wrong** in plain words, with the full details in the log.
- **Tools** per app: refreshing the status and saving the logs.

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
- [ ] **A Windows PC** for **myNBT Apps Manager**, the installer app.

### Steps

1. **Download** `myNBT-Apps-Manager-<version>.exe` from the [releases](../../../releases) page, or build it as in
   [Building](#building). It runs without installing.
2. **Connect:** enter the root password and select **Connect**. If the address is not the usual `169.254.199.99`, the
   magnifier in the address field searches the ENET network for the head unit on ports 22 and 31. If the PC has
   several network ports, pick the one the ENET cable is in under **Network adapter**; **Automatic** uses the one with a
   169.254 address.
3. **Select the app** in the list, read the note, tick both boxes and select **Install** (**Update** when it is
   already there). The app checks first that
   your head unit has everything the page needs, then copies the files and arms the startup guard.
4. **Restart the head unit.** iDrive loads the page on the next start.
   - On that first start the page checks itself for **2 minutes**. Don't turn off the ignition until then. If the
     head unit restarts sooner, the page is not loaded again until you install it once more.

**Removing** ? Select **Uninstall**, restart the head unit and reconnect to finish removing the files.
If the local restart helper is missing, restart manually. A manual restart also clears an abandoned Manager
lock. Wait for any other Manager to finish before restarting.

## Usage

Open **MENU → Multimedia → Boost**. The dials move as soon as the page is on screen; leave it with <kbd>BACK</kbd> or
<kbd>MENU</kbd> as on any iDrive page.

| Dial | Range | Step of the needle |
|---|---|---|
| **Boost (bar)** | 0 to 2.0 bar | 0.05 bar |
| **Torque (Nm)** | 0 to 640 Nm | 16 Nm |

The number in the middle is the exact value; the needle moves in the steps above. A dial shows `--` and rests at zero
when its value is missing or older than two seconds.

The dials refresh every 150 ms. Under **Tools** the Apps Manager refreshes the app's status and saves the logs. Details:
[apps/boost-and-torque/README.md](../apps/boost-and-torque/README.md).

## Troubleshooting

**Boost is not in the Multimedia menu.** The startup guard may have turned the page off after an early restart, or a
`disable_aacp.txt` file is on a USB stick in the car. The app then shows **Turned off**; select **Update** to install it again.

**The boost dial shows `--`.** The reader gets no answer from the engine. **Save logs** under **Tools** and look at
the reader log.

**The torque dial shows `--`.** iDrive sends no `engine.torque` yet; the page subscribes three seconds after start.
Save the logs: the page log shows the first value it got.

## Make your own page

Every app has a folder in `apps/`. A page that gets all its data from CDS needs no reader.

| Part | Where it runs | What it does |
|---|---|---|
| **Page** (`page/`) | inside iDrive (`HmiMain3D`), as a shared library | registers the page with iDrive's HMI framework, reacts to focus, subscribes to car data from CDS, swaps images and texts in the page's models |
| **Layout and art** (`page/page_layout.py`, `page/dial_images.py`) | on the PC, at build time | the page's XML and manifest, generated images and the texts in every language |
| **Optional reader** (`reader/`) | on the head unit, as a separate process | reads values the page cannot subscribe to (here: boost over MOST) and writes them to small records in `/fs/ram3` |
| **Installer** (`installer/`) | in the Windows installer app, over SSH | the app's entry in the Apps Manager: its files, the framework check, install, uninstall and diagnostics |

The Boost page reads pressure records from RAM, so a failing reader cannot take iDrive down with it, and the reader asks the car only
while the page is on screen. [Boost and Torque](../apps/boost-and-torque/README.md) describes each part in detail and
is the template for new pages.

```
apps/<name>/        page/, installer/, README and optional reader/ with ram_files.h
platform/idrive/    shared PluginApp declarations, startup guard and logging
platform/most-dsi/  MOST and DSI client used by readers
manager/            myNBT Apps Manager, the Windows installer app
tools/build/        QNX toolchain lookup and ELF helper
tools/ci/           packing of the private build inputs for GitHub Actions
```

## Building

You need the QNX SDP 6.5.0 (`qcc`, `ntox86-g++`), Python 3 with Pillow, Node.js 24, and the head unit's
`libAppFramework.A.so` and `libCoreFramework.A.so` copied from your own NBT into `local/hmi-libs/` (they are not part of
this repository).

```powershell
python apps/android-auto-and-carplay/python-installer/make_payload.py --built <QNX-output> --pem-dir <PEM-folder>
python tools/build/build_manager_payload.py
npm ci
npm run dist
```

Build the phone programs and plugin resources with `apps/android-auto-and-carplay/tools/build/build_all.py`
from the same clean, published Git revision. Use its output folder for `--built`, including `nbt_carplay`
and `nbt_decoder`. Supply `cert.pem`, `key.pem` and `ca.pem` with `--pem-dir`. Keep the default phone version
so the manifest identifies the commit and ends in `+CLEAN`.

`build_manager_payload.py` stages the pages and phone package, runs each production loader and records the
revision and checksums in `build/manager-bundles.json`. `npm run dist` repeats the checks before packaging.
Rebuild after changing revisions or staged files. `npm start` runs the app from source.

Tests: `tools/test/run_host_tests.sh` (Linux or the `qnx-open-host` container) and `npm test`.

### Demo mode

`npm run demo` opens the Apps Manager with a pretend head unit, so every screen can be tried without a car. Nothing is
sent over the network. The **Demo** menu switches what the pretend head unit does: which apps it has installed, what
the search finds, whether Connect works, whether install and uninstall succeed or fail, which network adapters the PC
has, and a slow speed to watch each install step. A red **DEMO** badge stays in the corner.

## Credits and license

- Created by **Kamil Bugla** ([Kammelleon](https://github.com/Kammelleon)).
- The MOST and DSI client comes from **NBT-AAD** by nanaisu
  ([Sq00ky/Supra-iDrive6-Android-Auto](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)).

Licensed under the [GNU GPL version 3](../LICENSE-GPL-3.0.txt) with an **author attribution** term: every copy and every
work based on it must keep

> Based on myNBT-iD4-Apps by Kamil Bugla (Kammelleon), https://github.com/Kammelleon

The MOST and DSI client stays under the
[PolyForm Noncommercial License 1.0.0](../LICENSE-PolyForm-Noncommercial-1.0.0.md), so the readers built with it may
only be used for noncommercial purposes. Which file is under which license: [LICENSE.md](../LICENSE.md) and [NOTICE.md](../NOTICE.md).

Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)

## Disclaimer

**Unofficial, experimental hobby project.** It is not affiliated with, authorised by or endorsed by BMW AG or Harman.
BMW, iDrive and NBT are trademarks of their owners and are named only to say which systems the project works with.

**No warranty.** The software is provided "as is", without warranty of any kind. It runs inside the head unit's
iDrive and may cause restarts, loss of functions or, in the worst case, a head unit that needs specialist repair.
Installing and using it is at your own risk. Keep your eyes on the road: don't operate the head unit in a way that
distracts you from driving.
