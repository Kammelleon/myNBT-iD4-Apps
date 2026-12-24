<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- the Boost and Torque page, its data sources and installation -->

# Boost and torque

A page in **Vehicle information > Boost** showing boost and engine torque. It is a separate iDrive
app (`BoostAndTorque`) with its own installer. The main package does not contain it.

Boost is not in iDrive's car data (CDS), so `nbt_boost` reads it from the engine control unit by DID. **Detect
control units** in the Apps Manager selects the **Engine control unit table** for your car. You can also choose
the table yourself. Only tables that supply both pressure readings as unsigned two-byte values in hPa are listed.
Leave **Not selected** if your engine has no matching table. The boost reader stays off and torque still uses CDS.

| Folder | What it is | Licence |
|---|---|---|
| `page/` | the iDrive library `libBoostAndTorque.so`, its template and texts | GPL-3.0-only |
| `basic/`, `gauges/`, `bars/`, `classic/` | artwork, models and layout checks for each style | GPL-3.0-only |
| `reader/` | `nbt_boost`, which reads boost from the engine over the MOST diagnostic tunnel | GPL-3.0-only |
| `installer/` | Boost and torque descriptor and SSH operations for myNBT Apps Manager | GPL-3.0-only |
| `simulate_records.py` | moving boost samples for a PC or QEMU run of the page | GPL-3.0-only |

The page's own iDrive library subscribes to CDS `engine.torque` three seconds after startup, with a 100 ms
interval. It keeps the latest valid torque sample in memory and unsubscribes on close. The RAM files the page
and the boost reader share are named in `apps/boost-and-torque/ram_files.h`.

## Page

![Boost and Torque with sample readings](../../docs/images/boost-and-torque.png)

The page reads the boost record and the latest CDS torque sample every tick while it has focus, every 150 ms. The page
still reads an optional `speed` file in the app folder (1 for 250 ms, 3 for 100 ms). The Apps Manager removes it on
every install, so the page runs at the normal rate. Each dial shows a dash and goes dark when
its sample is missing, invalid or stale. Live boost and torque expire after two seconds, ambient pressure after
15 seconds.

Choose the style in Apps Manager when installing or updating. **Basic** is the default, with red rings and
iDrive text labels. **M Gauges** has two 344-pixel dials that shrink to 250 pixels in split screen.
**Classic** looks built in: two factory-style gauges with iDrive's own text.
**M Bars** has two horizontal bars. Both M styles use 48 blades in eight sectors, with a white leading blade.

Boost spans 0–2 bar and torque 0–800 Nm. The numbers keep their values outside the scale, including negative
readings. **OPTION → Settings → Units** selects automatic, metric or imperial. Automatic follows the car's
pressure and torque choices independently. Boost uses hundredths of a bar or tenths of a psi. Torque uses
whole Nm or lb-ft. The scale captions change with the units and the pointers keep their positions,
except in Classic, whose scales end at 32 psi and 600 lb-ft.

While it has focus the page writes `<ms> <period_ms>` to the want record and removes it on blur. With a table selected it
copies the reader to RAM and runs it with `--idle-exit 20`, its output appended
to `RAM3_BOOST_LOG`. While no boost value arrives the page starts it again after 5, 10, 20 and 40 seconds, then
every 80 seconds. A second reader ends at once on the reader's lock. The page's own log is `RAM3_BOOST_PAGE_LOG`,
written by the [session log](../../platform/session-log/README.md), which also takes in the reader's messages.

Before disarming the page for replacement or removal, the installer creates the RAM directory
`RAM3_BOOST_STOP`. The page stops renewing demand and launching helpers, and the reader exits.
A successful page start clears the stop marker.

### Startup guard

On the first start after an install the page must stay loaded for two minutes. A boot that ends sooner leaves an
`attempt` marker, and the next start disables the page. After the two minutes the page writes `proven`, and later
starts can be as short as they like. An iDrive restart within the same head unit boot always disables the page.
`disable_aacp.txt` on either USB port vetoes the start. Reinstalling clears the markers.

The first display has a separate trial. Before updating either dial the page records `drawing`.
After iDrive accepts all image and text models and the page stays focused for another 20 seconds,
the page renames it to `displayed`. Leaving early cancels the trial until the next visit.
An interrupted trial disables the next start. Reinstalling resets the trial.

## Reader

`nbt_boost` reads pre-throttle and ambient pressure from DME 0x12 using the selected table's DIDs. The only UDS
service it sends is ReadDataByIdentifier (0x22), one request at a time. A DDE7 diesel gives both pressures through its
[temporary list](../../platform/diagnostic-list/README.md) instead.

See the [reader guide](READER.md) for control unit settings, polling, RAM records and exit codes.

## Build

The page needs Python with Pillow, the QNX SDP 6.5.0 and the head unit's `libAppFramework.A.so` and
`libCoreFramework.A.so`. Output goes under `build/`, which git ignores.

```powershell
$env:PYTHONPATH = (Resolve-Path ../../build/boost-and-torque/deps).Path
python -B reader/build.py
foreach ($style in "basic", "gauges", "bars", "classic") {
    python -B page/build.py --fw ../../local/hmi-libs --style $style
    python -B -W error "$style/test_panel.py"
}
```

Omitting `--style` builds Basic. The output directories are `page` and `page-<style>` for the others.

The page build writes `payload/` with `symbols.txt`, which lists the framework library that provides each import.
The reader build writes `build/boost-and-torque/reader/nbt_boost` and `symbols.txt`. With `--cluster <nbt_cluster>
--car-libs <extracted firmware root>` it also checks every import against the car's libraries.

## Host tests

Run `tools/test/run_host_tests.sh` on Linux or in the `qnx-open-host` container with the repository mounted.

Run `npm test` from the repository root to test the installer against a fake head unit and compare SSH commands
and stdin hashes with the Python reference fixture.

## Install

1. Connect the Windows PC to the original NBT over ENET with the ignition on and SSH root access enabled.
2. Open the **myNBT Apps Manager** portable app. Enter the head unit address (normally `169.254.199.99`), SSH port
   (normally `22`), user (`root`) and password, then select **Connect**.
3. Select **Boost and torque** and its style. Detect or choose the engine table, then choose **Units**.
4. Select **Install** (**Update** when the app is already there). The app checks the framework, copies the app files to
   `/var/opt/hmi/data/rw/Plugins/BoostAndTorque/` and arms the startup guard. Each install restores normal speed.
5. When prompted, restart the head unit and open **Vehicle information > Boost**.

To run from source, stage the built page and reader from the repository root, then start Electron.

```powershell
$boost = "build/boost-and-torque"
$programs = @("$boost/reader/nbt_boost", "$boost/reader/nbt_log")
node manager/tools/stage_payload.js boost-and-torque "$boost/page" @programs
foreach ($style in "gauges", "bars", "classic") {
    node manager/tools/stage_payload.js "boost-and-torque/$style" "$boost/page-$style" @programs
}
node tools/test/sport_package.js boost-and-torque
npm start
```

The staging tool accepts the page output directory or its `payload` subdirectory. It copies the validated files
to `build/payload/boost-and-torque/`, with the other styles in folders of their own.

## Usage

| App control | What it does |
|---|---|
| **Refresh status** | Logs the installation state, RAM records, guard markers and refresh setting |
| **Download logs of this app** | Saves page, reader and session logs to `mynbt/logs/nbt` and opens the folder |
| **Uninstall** | Removes the app folder and the reader's copy in RAM |

`simulate_records.py <ram-directory>` supplies moving boost samples using the PC's monotonic clock. For QEMU, use a
folder mapped to the guest's `/fs/ram3` and add `--follow-want`.
