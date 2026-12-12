<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Operation, limits and verification of the N55 page -->

# Boost Sport for NBT Classic

Open **Multimedia → Boost Sport**. The header reads **Boost**. The separate menu entry lets the original
Boost and Torque app stay installed. The flag requests fresh readings and Back belongs to iDrive.

![Instrument preview with stationary vehicle readings](../../docs/images/boost-sport.png)

The preview uses a representative background. BMW draws the header, toolbar and page background on the head unit.
The deployable app contains no recorded values, generated telemetry, video source or emulator adapter.

## What appears on the page

| Reading | Primary BMW CDS property | DME fallback | Display |
|---|---|---|---|
| Engine speed | `engine.RPMSpeed` | `4807` | RPM, scale to 8000 |
| Road speed | `driving.speedActual` | `4AB1` | km/h |
| Engine torque | `engine.torque` | None | Signed Nm, bar to 600 |
| Coolant | `engine.temperature.engine` | `4300` | °C, scale to 160 |
| Oil | `engine.temperature.oil` | `4402` | °C, scale to 160 |

The signed numerical reading remains visible beyond the bar end. A dash means unavailable. Zero is a valid sample.
The colored ranges are display references. The red marks use the lower edges of the stock component protection
ranges in the [BMW N55 training manual, p. 93](https://bmwtechinfo.bmwgroup.com/tech_training_manual/ST916%20N55%20Engine.pdf#page=93).
They are 117 °C for coolant and 150 °C for oil. The thresholds of a particular Stage 2+ calibration are unknown.
This page is experimental and provides no independent overtemperature alarm.

Edit [scales.cfg](scales.cfg) before building. Use two lines, `rpm=8000` and `nm=600`, with a final newline.
Supported RPM scales are 6000, 7000, 8000 and 9000. Torque scales are 500, 600, 640, 700, 750, 800, 900 and 1000.
To adjust just the staged copy, edit `build/payload/boost-sport/scales.cfg` and reinstall with the local Manager.
A rebuild replaces the staged copy. These settings affect only the bars and labels.

## Lifecycle and isolation

* `libBoostSport.so` loads as one toolbar state, Etch 216. Model 31 takes a dynamic transparent PNG.
  Image ID 56892 is only the factory flag. The app creates no WAL window and changes no camera or system routing.
* `sport_panel` runs separately from HMI. It draws the 1024 × 374 panel on the CPU, coalesces identical frames
  and publishes at most 128 KiB per image. The page checks ownership, session, age and checksum. The refresh
  interval is at least 150 ms. Within a visit it skips image updates when the checksum and size are unchanged.
  The painter starts at round-robin priority 8 and falls back to inherited scheduling if explicit scheduling
  fails. A painter that left is started again at most once per visit. Actual frame rate on the head unit remains
  unmeasured.
* The page subscribes to [BMW CDS](https://bimmergestalt.github.io/BMWConnectedAnalysis/cds/) change events at its
  first visit, three seconds after the start at the earliest: 200 ms for the fast fields, one second for the
  temperatures. The framework stores a subscription's handler before the request leaves, so the reply always finds
  it. A steady value sends no event, so the focused page asks for a field that stayed quiet for one second
  (temperatures: 2.5 s). Each property can have one unanswered GET. After five seconds without a delivery,
  polling for that property stops for the HMI session. The subscription stays active. Deliveries while the
  page is hidden settle pending GETs. Fast readings expire after 2.2 s, temperatures after 5 s. The handlers
  stay registered because the framework's handler table has no lock against a delivery that is looking one up.
* Delayed work in the Classic framework is stamped with the wall clock and would wait if the clock were set back.
  The refresh and the startup proof are therefore timed by two small threads on elapsed time, which only post to
  the page's dispatcher.
* The page can request missing fields after it logs `image update accepted` and CDS has had 2.2 s to deliver.
  The fallback comes from
  [nbt_sport](reader/README.md). It shares the Boost and Torque reader lock, reads one DID at a time and
  never writes ECU settings. Later starts skip DME-refused fields for the rest of the visit.
  The RPM signal
  at nonzero engine speed and all four fallback replies still require verification on the installed DME.
  The [MEVD172 reference](https://emdzej.github.io/ediabasx-docs-sgbd/sgbd/mevd172/) is a starting point.
* Focus loss withdraws demand and stops publishing panel requests. On entry, the dispatcher clears any retained
  image with a transparent 1024 × 374 PNG before submitting the first frame. The HMI session allows 40,000 image
  updates, including clears. The last update clears the image, withdraws demand and leaves the page blank until
  the HMI restarts. Helpers exit after inactivity. There is no global input hook. The panel and reader use
  the app's RAM files and the shared reader lock. Persistent changes are confined to
  `/var/opt/hmi/data/rw/Plugins/BoostSport`.

## Build and check from the repository root

Use QNX SDP 6.5 for x86, Python with Pillow, Node and the two Classic framework libraries in `local/hmi-libs`.

```sh
python -B apps/boost-sport/build.py
node apps/boost-sport/installer/stage.js
node apps/boost-sport/test_package.js
npm test
```

The local package test installs and removes all seven actual files on a disposable directory using the extracted
framework libraries. The C++ tests in `tools/test/run_host_tests.sh` exercise the reader, both guards, faults and
the page lifecycle.
`python -B apps/boost-sport/panel/test_panel.py` also requires a host C compiler and zlib development files.

Use [Apps Manager](../../manager/README.md) with `build/payload/boost-sport`. The ZIP in
`build/boost-sport/page` omits the arming marker and the Manager symbol map. Copying that ZIP alone is insufficient.

## Recovery and first hardware verification

The shared guard writes `attempt` before creating the page. After two minutes the page writes `proven` and removes
`attempt`. An unfinished attempt or a second load during the same head unit boot disables the app. An installation
proves its start once: with `proven` in place a later start writes nothing to flash, so a drive that ends within
two minutes cannot disable the app, and only the second load within one boot still does. A USB drive with
`disable_aacp.txt` vetoes loading when detected. The guard cannot prevent a first crash or a loader fault before
the guard runs.

The page proves image updates once per installation. A trial visit writes `active` before its first image
call, including an entry clear. After 20 seconds the page writes `displayed`, removes `active` and logs
`image updates stable`. It logs `image stability proof not written` if it cannot write the proof. If the visit
ends earlier, the page removes `active` after the last image call returns and tries again on the next visit.
If the head unit goes down while `active` is there, the next start disables the app. After `displayed` exists
no visit writes to flash, so
switching the car off on the page is harmless.

A reinstall removes `proven`, `displayed` and `active` once the new files are in place and before it arms them,
so the new library proves itself. A page that keeps running from the replaced library compares the library file
with the one it was loaded from and leaves these markers alone. When that lookup fails, the page writes no proof
and tries again, and a display that is not proven yet stays blank for that visit.

A fault while the page is shown (no frame from the painter, a refused image, a failed timer) ends that visit and
clears the panel with up to three attempts while focused. The next visit tries again. After three faults the
page stays blank until the next start of the head unit. Running out of image updates leaves the fault count alone.

Verify on a parked vehicle. Check startup in Manager, open the page and compare RPM, signed torque and both
temperatures against independent readings. Verify the stationary speed and the return to iDrive via Back.
Export the page, reader and panel logs. Confirm units, byte order and nonzero RPM before relying on any reading.
Do not infer camera priority or stability from a successful build or an accepted image. Verify camera handoff
separately under controlled conditions. If a guard trips, collect the logs before considering a reinstall.
The Manager can remove the app. An interrupted first display leaves its `active` marker until a successful
reinstall.

See [LICENSE.md](LICENSE.md) for the noncommercial restriction on the linked diagnostic reader.
