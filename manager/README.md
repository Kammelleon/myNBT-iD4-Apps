# myNBT – iDrive 4 Apps

[![Latest release](https://img.shields.io/github/v/release/Kammelleon/myNBT-iD4-Apps?label=release&include_prereleases)](https://github.com/Kammelleon/myNBT-iD4-Apps/releases)
[![License](https://img.shields.io/badge/license-GPL--3.0%20%2B%20attribution-blue)](#credits-and-license)
[![Head unit](https://img.shields.io/badge/head%20unit-NBT%20%C2%B7%20iDrive%204-0066b1)](#requirements)
[![Platform](https://img.shields.io/badge/QNX-6.5%20x86-555)](#building)

Custom pages for the original NBT head unit (iDrive 4, F-series 2013–2016), running on the head unit itself,
without a phone. Each app adds its own page to the iDrive menu, with its own layout, graphics and texts, driven by
the iDrive controller like any stock page and filled with live data from the car.

<img src="../docs/images/boost-and-torque.png" width="760" alt="Boost and Torque preview showing 1.28 bar and 520 Nm">

<sub>Boost and Torque with sample readings. See
[Available apps](#available-apps).</sub>

[![Apps](https://img.shields.io/badge/Apps-0969da?style=for-the-badge)](#available-apps)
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
| [**Boost and Torque**](#boost-and-torque) | **Vehicle information > Boost** | Two dials: boost in bar (0 to 2.0) and engine torque in Nm (0 to 800) | Boost from the DME over MOST (DIDs 4205 and 4201); torque from CDS `engine.torque` |
| [**Performance**](#performance) | **Vehicle information > Performance** | N55 RPM, speed, torque, coolant and oil | CDS; oil from the engine's own sensor where its control unit has one |
| [**Acceleration Timer**](#acceleration-timer) | **Vehicle information > Acceleration** | 0–100, 100–200 and 80–120 km/h times with last and best results | Road speed from CDS |
| [**Trip and Fuel**](../apps/trip-and-fuel/README.md) | **Vehicle information > Trip and Fuel** | Consumption, range, tank, trip averages, odometer, temperatures and battery charge | CDS |
| [**Trip Cost**](../apps/trip-cost/README.md) | **Vehicle information > Trip Cost** | What the fuel of the trip costs in euros, now, on average, per hour and to fill the tank | CDS and the trip computer |
| [**G-Force**](../apps/g-force/README.md) | **Vehicle information > G-Force** | Lateral and longitudinal g with peaks, throttle, steering and brake | CDS |
| [**xDrive**](../apps/xdrive/README.md) | **Vehicle information > xDrive** | Switches xDrive on and off while the car stands in P, or with a manual gearbox on its parking brake, and shows the driven axles | DSC and transfer case diagnostic data over MOST |
| [**My BMW**](../apps/my-dash/README.md) | **Vehicle information > My BMW** | Boost, rail pressure, lambda, temperatures, fuel and battery on one page, for petrol and diesel | Engine and gearbox control unit data over MOST |
| [**Modo Soviético**](../apps/modo-sovietico/README.md) | **Vehicle information > Modo Sovietico** | Oil pressure with lowest and highest, boost/rail/lambda against targets, temperatures, RPM, speed and torque | Engine DIDs over MOST plus CDS; engines with an oil pressure sensor |

### Boost and Torque

<img src="../docs/images/boost-and-torque.png" width="760" alt="Boost and Torque page: 1.28 bar boost and 520 Nm torque">

Boost pressure in bar on the left dial, engine torque in Nm on the right. The dials move with the car's values a few
times a second while the page is on screen. Details: [apps/boost-and-torque](../apps/boost-and-torque/README.md).

### Performance

<img src="../docs/images/performance-boost.png" width="760" alt="Performance Dashboard page in iDrive with engine speed and torque on two dials">

The preview illustrates the instruments. iDrive supplies the page background, header and flag toolbar.
The default scales cover 8000 RPM and 700 Nm. See the [app guide](../apps/boost-sport/README.md)
for scale settings, startup protection and unverified hardware behavior.

### Acceleration Timer

<img src="../docs/images/acceleration-timer.png" width="760" alt="Acceleration page in iDrive with a timed run, the speed trace and last and best times">

Stop until the page reads **READY**, then accelerate: the page times 0–100, 100–200 and 80–120 km/h and keeps the
last and best time of each while the head unit runs. It installs separately from Performance; both can be
installed together. See the
[app guide](../apps/acceleration-timer/README.md) for timing accuracy and limits.

### Android Auto and CarPlay

One app installs both: Android Auto starts with an Android phone, CarPlay with an iPhone, both over USB. It comes from the
releases of [valinet/nbt-aacp](https://github.com/valinet/nbt-aacp): the Manager lists them, says when a newer one than
yours is out, downloads the one you pick, checks it against GitHub's checksum and installs it. **Download for later**
keeps a version on the PC for installing in the car without the internet, and an older version can be picked when a
new one makes trouble. Details: [apps/android-auto-and-carplay](../apps/android-auto-and-carplay/README.md).

## myNBT Apps Manager

<img src="../docs/images/apps-manager.png" width="760" alt="myNBT Apps Manager start screen with the connection form and the apps">

A small Windows app that installs, updates and removes the apps on the head unit over the ENET cable. It runs without
installing.

- **Auto-connect** finds the head unit over ENET, reads its address and checks whether SSH is open. It signs in to an
  unlocked unit by itself; a locked one is opened first with **Open SSH**.
- **Manual** takes the address, port, user and password by hand, with a search and the same SSH check.
- **Shows each app** with a picture of its page, whether it is installed, and **Install**, **Update** or **Uninstall**.
- **Checks before it writes:** it makes sure the head unit has everything the app needs, copies the files, reads them
  back and arms the [startup guard](#features). A new installation requires your confirmation.
- **Says what went wrong** in plain words, with the full details in the log.
- **Keeps logs:** its own, one per start, in `mynbt/logs/installer` next to the program, and what **Download NBT logs**
  fetches from the head unit in `mynbt/logs/nbt`. [What the head unit keeps](../platform/session-log/README.md).
- **Apps while driving** (**Additional options**, off by default) is for cars from Australia, Hong Kong and
  Taiwan, where iDrive greys out added apps unless the car is parked. It works after a restart of the head unit, for the
  dashboards installed or updated with this version; newer versions of Android Auto and CarPlay do the same by themselves.
  Nobody has tried it with our dashboards in such a car yet. Follow the law where you drive.
- **Reopen last page** (**Additional options**, off by default) opens the dashboard you had on the screen again when
  iDrive starts and after the rear camera. A page you left yourself stays closed. It works after a restart of the head
  unit, for the dashboards installed or updated with this version. Nobody has tried it in a car yet.
- **Tools** per app: refreshing the status and downloading its logs.
- **Updates itself:** it says when a newer version is out and puts it in place once you agree.

### Updates of the Manager

Versions up to 1.1.1 can't update themselves: download the next one by hand from the [releases](../../../releases) page.
From then on the Windows exe asks GitHub for a newer version each time it starts. Without the internet it says nothing.

1. **Download now** gets the new version in the background and checks its size and its checksum against GitHub's.
   Nothing is downloaded before that.
2. **Restart now** opens the new version and closes the old one. The button waits while the Manager works on the head
   unit. With **Later** the download is kept, and the next start offers the restart again.
3. The new version takes the place of the old file, so one Manager is left.

The file keeps its name and folder, so shortcuts and a name you gave it stay valid. If the name has a version number in
it, that number stays the old one; the version that runs is in the window's title.

From 1.4.2 on the Mac app and the Linux AppImage update themselves the same way. A copy unpacked from the `.tar.gz` only
says that a newer version is out and opens the releases page. On a Mac, move the app to **Applications** first: macOS
does not let an app change itself in the folder it was downloaded to.

The old file stays until the new version's window is open. If anything fails before that, the old version goes on
working and the notice links to the releases page.

## Install

> [!CAUTION]
> Only for the original NBT (iDrive 4). **Not** for CIC (iDrive 3), NBT Evo (iDrive 5 and 6) or EntryNav.

> [!WARNING]
> Experimental software that runs inside the head unit's iDrive. Installing or using it may cause unexpected
> restarts or loss of other functions. Read the [disclaimer](#disclaimer) before you start.

### Requirements

- [ ] **A car with the original NBT** (shows up as **HU_NBT** in coding tools).
- [ ] **SSH root access to the NBT.** The Apps Manager opens SSH itself over the ENET cable (UDS Seed/Key), so no
      feature code or external unlock tool is needed, and it can close SSH again. A unit unlocked another way works too.
- [ ] **An ENET cable** from the laptop to the OBD port, with the ignition on. The NBT is normally at `169.254.199.99`.
- [ ] **A PC** for **myNBT Apps Manager**, the installer app: Windows, or [macOS or Linux](#macos-and-linux).

### Checking SSH access

Checking and searching only read. They don't open SSH, change the firewall or restart the head unit.

The SSH unlock itself (**Open SSH** below) is the work of **mmsa-tech** ([nbt-tool](https://github.com/mmsa-tech/nbt-tool));
the Manager reimplements it. See [Credits](#credits-and-license).

**Auto-connect** asks the car over the ENET diagnostic port which head unit is on the cable:

- **Unit unlocked:** the Manager signs in as root with the built-in factory password. A unit with another password
  refuses it; the password field then appears for your own.
- **Unit locked:** **Open SSH** opens the SSH service after a confirmation and saves the unit's original state on this
  PC first. The Manager signs in once SSH answers.
- **No answer or an unclear state:** nothing is changed. Check the cable, the ignition and the network adapter.

If nothing answers over ENET, **Auto-connect** looks for the head unit over Wi-Fi: the car's own network or an adapter
with a Wi-Fi. This needs **Enable SSH and SFTP on port 8000** in the Developer Options of Android Auto and CarPlay. It
asks the last address, `192.168.105.1` and then every address of the network the PC is on, on port 8000. The form opens
with the address it found, and you enter the password of the web interface.

**Manual** shows the full form. The magnifier asks over ENET first, then over Wi-Fi, and then searches ports 22 and 31
for an SSH server. **Check SSH** does the same check as Auto-connect and never replaces an address you typed.

Use a direct ENET cable and check the adapter and address before signing in. The Manager accepts any SSH host key
without prompting. In **Manual** you enter the password for each login. The address, port and user
of the last manual login that worked are filled in at the next start; the password is not kept.

Connecting can finish a removal you requested before the last restart.

**Close SSH** appears while connected, if the check found an original state saved by this Manager. After a
confirmation it disconnects, closes SSH and restores that state. After a manual connection without **Check SSH** the
button is not shown.

If the unit was opened by another tool there is no saved state. **Close SSH** then forces only the stock locked state
(debug off, port 22 refused) after a confirmation, and cannot undo the other tool's changes. It acts only on a unit
that is cleanly open (debug on with a real SSH server answering); a unit in an unknown state is left alone. It is
offered only while disconnected: choose **Manual**, then **Check SSH**.

### Steps

1. **Download** `myNBT-Apps-Manager-<version>.exe` from the [releases](../../../releases) page, or build it as in
   [Building](#building). It runs without installing.
2. Choose **Auto-connect**. If it does not find the unit, use **Manual**. [How the SSH check works](#checking-ssh-access).
3. **Select the app** in the list, read the note, tick both boxes and select **Install** (**Update** when it is
   already there). The app checks first that
   your head unit has everything the page needs, then copies the files and arms the startup guard.
4. **Restart the head unit.** iDrive loads the page on the next start.
   - On that first start the page checks itself for **2 minutes**, and a message on the screen counts them down. It
     may wait behind the head unit's welcome screen. Don't turn off the ignition until then. If the head unit restarts sooner,
     the page is not loaded again until you install it once more.

**Removing** ? Select **Uninstall**, restart the head unit and reconnect to finish removing the files.
If the local restart helper is missing, restart manually. A manual restart also clears an abandoned Manager
lock. Wait for any other Manager to finish before restarting.

### macOS and Linux

Each release also has a `.dmg` for Macs (`arm64` for Apple silicon, `x64` for Intel) and an AppImage and a `.tar.gz` for
64-bit Linux. They hold the same apps as the Windows exe, and update themselves as
[described above](#updates-of-the-manager). Versions up to 1.4.1 can't: download the next one by hand.

- **macOS:** the app is not signed by Apple. When macOS refuses to open it, allow it once under **System Settings > Privacy
  & Security**. Logs go to `~/Library/Application Support/myNBT Apps Manager/logs`.
- **Local Network on macOS:** allow the app under **System Settings > Privacy & Security > Local Network** and start it
  again. Without that the Manager finds the car, but macOS stops every connection to it (`EHOSTUNREACH`). If the app is not in that
  list, allow Terminal there instead and start the Manager from it: `"/Applications/myNBT Apps Manager.app/Contents/MacOS/myNBT Apps Manager"`.
- **Linux:** make the AppImage executable and start it, or unpack the `.tar.gz` and start `mynbt-apps-manager` in its folder.
  Logs go to `mynbt/logs` next to it. When it does not start and names the SUID sandbox, the distribution blocks
  unprivileged user namespaces, which Electron's sandbox needs. Allow them for this program in the distribution's settings.
- **The network:** the ENET adapter needs a `169.254.x.x` address. A Mac takes one by itself once the ignition is on. In
  NetworkManager on Linux set the IPv4 method of that connection to **Link-Local Only**. When the adapter gets another
  address by itself, as with some ENET WiFi adapters, leave it as it is.
- **Connecting:** when **Auto-connect** finds nothing, use **Manual** with `169.254.199.99`.

Tried in a car: an F30 with the original NBT from macOS 26 on Apple silicon, run from source, and an F30 from a Linux laptop
over an ENET WiFi adapter, connected with **Manual**. The packages themselves have not been tried in a car yet.

#### From source

You need [Node.js](https://nodejs.org) 24, git, curl and 7-Zip (`brew install node sevenzip` on macOS,
`apt install 7zip` on Linux). The head unit files come from the official release, so no QNX SDP is needed.

```sh
git clone https://github.com/Kammelleon/myNBT-iD4-Apps.git
cd myNBT-iD4-Apps
git checkout v<version>                     # the release whose files you install, newer than 1.3.3
npm ci
node node_modules/electron/install.js       # npm may skip Electron's download script; this fetches it
sh manager/tools/payload_from_release.sh    # puts the release's head unit files into build/payload
npm start
```

`payload_from_release.sh` downloads the release exe, checks it against the release's `SHA256SUMS.txt` and extracts
only its `payload` folder. Logs go to `build/mynbt/logs`.

## Usage

Open **MENU → Vehicle information → Boost**. The dials move as soon as the page is on screen; leave it with <kbd>BACK</kbd> or
<kbd>MENU</kbd> as on any iDrive page.

| Dial | Range | Value per blade |
|---|---|---|
| **Boost (bar)** | 0 to 2.0 bar | ≈0.042 bar |
| **Torque (Nm)** | 0 to 800 Nm | ≈16.7 Nm |

The center shows the reading. The ring rounds to the nearest of 48 steps. A dial shows a dash and goes dark
when its value is missing or older than two seconds.

The dials refresh every 150 ms. Under **Tools** the Apps Manager refreshes the app's status and downloads its logs. Details:
[apps/boost-and-torque/README.md](../apps/boost-and-torque/README.md).

## Troubleshooting

**Boost is not in the Vehicle information menu.** The startup guard may have turned the page off after an early restart, or a
`disable_aacp.txt` file is on a USB stick in the car. The app then shows **Turned off**; select **Update** to install it again.

**The apps are grey unless the car is parked** (Australia, Hong Kong, Taiwan). Connect, tick **Apps while driving**
under **Additional options** and restart the head unit. Dashboards installed with an older Manager have to be updated first. If they
stay grey, download the logs: the page logs have a line that starts with `while driving:`. The head unit keeps the choice until
you turn it off, also when all apps are uninstalled.

**The boost dial shows a dash.** The reader gets no answer from the engine. **Download NBT logs** and look for
`reader:` in the page log.

**The torque dial shows a dash.** iDrive sends no `engine.torque` yet; the page subscribes three seconds after start.
Download the logs: the page log shows the first value it got.

## Make your own page

Every app has a folder in `apps/`. A page that gets all its data from CDS needs no reader.

| Part | Where it runs | What it does |
|---|---|---|
| **Page** (`page/`) | inside iDrive (`HmiMain3D`), as a shared library | registers the page with iDrive's HMI framework, reacts to focus, subscribes to car data from CDS, swaps images and texts in the page's models |
| **Layout and art** (`panel/layout.py`, `page/template.xml`) | on the PC, at build time | the page's XML and manifest, generated images and the texts in every language |
| **Optional reader** (`reader/`) | on the head unit, as a separate process | reads values the page cannot subscribe to (here: boost over MOST) and writes them to small records in `/fs/ram3` |
| **Installer** (`installer/`) | in the Windows installer app, over SSH | the app's entry in the Apps Manager: its files, the framework check, install, uninstall and diagnostics |

The Boost page reads pressure records from RAM, so a failing reader cannot take iDrive down with it, and the reader asks the car only
while the page is on screen. [Boost and Torque](../apps/boost-and-torque/README.md) describes each part in detail and
is the template for new pages.

```
apps/<name>/        page/, installer/, README and optional reader/ with ram_files.h
platform/idrive/    shared PluginApp declarations, startup guard and the watch over a page's refreshes
platform/session-log/ the log of a page, in memory and on the hard disk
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
python tools/build/build_manager_payload.py
npm ci
npm run dist
```

`build_manager_payload.py` builds and stages the apps, runs each production loader and records the
revision and checksums in `build/manager-bundles.json`. `npm run dist` repeats the checks before packaging.
Rebuild after changing revisions or staged files. `npm start` runs the app from source.

`npm run dist:linux` and `npm run dist:mac` package the same staged files, each on its own system. The apps themselves
still need the QNX SDP, so the workflow [packages.yml](../.github/workflows/packages.yml) takes them from a published
release: it runs when a release is published, builds both and adds them and their checksums to that release.

Tests: `tools/test/run_host_tests.sh` (Linux or the `qnx-open-host` container) and `npm test`.

### Test on real QNX

`npm run test:qnx` starts QNX 6.5 in an emulator and runs every workflow of the Apps Manager against it over SSH, with
the built apps and two real releases of the phone package. A command that is missing on the head unit, refuses an option
or answers in another way than expected fails the test. It needs Windows and:

- the QNX SDP 6.5.0 in `C:/QNX650`, or its folder in `NBT_QNX650`;
- QEMU: the full path of `qemu-system-x86_64` or `qemu-system-i386` in `NBT_QEMU`, unless `qemu-system-i386` is on the PATH;
- the apps built by `build_manager_payload.py`;
- two release packages (`.zip`) of the phone project in `build/phone-packages`, or their folder in `NBT_PHONE_PACKAGES`.

The machine has only the commands the head unit has ([commands.txt](tools/qnx/commands.txt)) and the same kind of file
system. Every command it got, with its exit code and error output, is in `build/qnx/<test>/commands.json`.

It does not cover what needs the car: the programs from the SDP stand in for the head unit's own copies, iDrive does not
run, and the restart through the car's gateway is not sent.

### Demo mode

`npm run demo` opens the Apps Manager with a pretend head unit, so every screen can be tried without a car. Nothing is
sent over the network. The **Demo** menu switches what the pretend head unit does: which apps it has installed, what
the search finds, whether SSH is open or locked, whether Connect works, whether install and uninstall succeed or fail, which network adapters the PC
has, whether a newer Apps Manager is out, and a slow speed to watch each install step. A red **DEMO** badge stays in
the corner.

## Credits and license

- Created by **Kamil Bugla** ([Kammelleon](https://github.com/Kammelleon)).
- The MOST and DSI client comes from **NBT-AAD** by nanaisu
  ([Sq00ky/Supra-iDrive6-Android-Auto](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)).
- The SSH unlock over ENET is the work of **mmsa-tech** ([nbt-tool](https://github.com/mmsa-tech/nbt-tool)): the HSFZ
  transport, the UDS sequence and the NBT security-access key. The Manager's opener is an independent reimplementation.

Licensed under the [GNU GPL version 3](../LICENSE-GPL-3.0.txt) with an **author attribution** term: every copy and every
work based on it must keep

> Based on myNBT-iD4-Apps by Kamil Bugla (Kammelleon), https://github.com/Kammelleon

The MOST and DSI client stays under the
[PolyForm Noncommercial License 1.0.0](../LICENSE-PolyForm-Noncommercial-1.0.0.md), so the readers built with it may
only be used for noncommercial purposes. Which file is under which license: [LICENSE.md](../LICENSE.md) and [NOTICE.md](../NOTICE.md).

Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)

Required Notice: Copyright (c) 2026 mmsa-tech, nbt-tool contributors (https://github.com/mmsa-tech/nbt-tool)

## Disclaimer

**Unofficial, experimental hobby project.** It is not affiliated with, authorised by or endorsed by BMW AG or Harman.
BMW, iDrive and NBT are trademarks of their owners and are named only to say which systems the project works with.

**No warranty.** The software is provided "as is", without warranty of any kind. It runs inside the head unit's
iDrive and may cause restarts, loss of functions or, in the worst case, a head unit that needs specialist repair.
Installing and using it is at your own risk. Keep your eyes on the road: don't operate the head unit in a way that
distracts you from driving.
