<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Operation, limits and verification of the N55 page -->

# Performance for NBT Classic

Open **Vehicle information → Performance**. The header reads **Performance Dashboard**. The separate menu entry lets the original
Boost and Torque app stay installed. The flag (not in Classic) requests fresh readings. Back returns to Vehicle information.
The acceleration timer is a separate app, [Acceleration Timer](../acceleration-timer/README.md), with its own
menu entry. Either app can be installed alone or next to the other.

![Performance Dashboard page in iDrive with simulated readings](../../docs/images/performance-boost.png)

The preview is the 1024 × 374 page cropped from a QEMU frame with simulated CDS readings. iDrive draws the
header and toolbar outside this area. The PC build renders Saira Condensed Bold for values and Medium
for captions and scales under the [SIL Open Font License 1.1](../../platform/sport-page/panel/fonts/OFL.txt).
The deployable app contains no recorded values, generated telemetry, video source or emulator adapter.

Choose the style in Apps Manager when installing. Every style is a package of its own with the same readings and units;
to change it, install the app again with another one.

| Style | Look |
|---|---|
| [Basic](basic) (default) | large numbers with bars under them |
| [M Gauges](gauges) | two dials in M colors, a white blade marks the reading |
| [M Bars](bars) | a thin bar in M colors under each number |
| [Classic](classic) | as if built in: factory-style gauges and iDrive's own font, with the knob beside the page |

With iDrive's split screen on, every style keeps all readings and moves them closer together.

## What appears on the main page

| Reading | BMW CDS property | DME fallback (N55 only, off) | Display |
|---|---|---|---|
| Engine speed | `engine.RPMSpeed` | `4807` | RPM, dial to 8000 |
| Road speed | `driving.speedActual` | `4AB1` | km/h |
| Engine torque | `engine.torque` | None | Signed Nm, dial to 700 |
| Coolant | `engine.temperature.engine` | `4300` | °C, red from 117 |
| Oil | `engine.temperature.oil` | `4402` | °C, red from 150 |

The signed numerical reading remains visible beyond the end of its dial. A dash means unavailable. Zero is a valid sample.

The page shows CDS values only. The DME fallback reads MEVD17.2 DIDs, known for the N55 only, so it is built in
but turned off (`SPORT_DME_FALLBACK` in [measurements.hpp](../../platform/sport-page/measurements.hpp)).
The colored ranges are display references. The red marks use the lower edges of the stock component protection
ranges in the [BMW N55 training manual, p. 93](https://bmwtechinfo.bmwgroup.com/tech_training_manual/ST916%20N55%20Engine.pdf#page=93).
They are 117 °C for coolant and 150 °C for oil. The thresholds of a particular Stage 2+ calibration are unknown.
This page is experimental and provides no independent overtemperature alarm.

Edit [scales.cfg](scales.cfg) before building. Use two lines, `rpm=8000` and `nm=700`, with a final newline.
Supported RPM scales are 6000, 7000, 8000 and 9000. Torque scales are 500, 600, 640, 700, 750, 800, 900 and 1000.
To adjust just the staged copy, edit `build/payload/boost-sport/scales.cfg` and reinstall with the local Manager.
A rebuild replaces the staged copy. These settings affect only the rings and their numbers.

## Lifecycle and isolation

* `libBoostSport.so` loads as one Etch 216 plugin with one toolbar state.
  Classic loads `BoostSport_ALL_Images.zip` at startup.
  The PC build generates the captions, numerals, dial numbers and ring sectors. No image fills the panel, so
  iDrive's own background shows between them. Image ID 56892 is the factory flag. The app creates no WAL window and changes no camera or system routing.
* The dispatcher selects installed image IDs at intervals of at least 150 ms. It sends only changed models.
  RPM and torque round to the nearest of 48 blades. Each ring is cut into eight sectors of six blades that change on
  their own, and both dials use the same sector images ([dial.py](../../platform/sport-page/panel/dial.py)). The last
  eighth of the engine speed is the red zone. A temperature turns red at its threshold. Missing fields leave their ring dark.
  The page reads both scales on entry and falls back
  to 8000 RPM and 700 Nm together if the file is absent or invalid.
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
* With the fallback built in (N55 only), the page can request missing fields after it logs `panel ready` and CDS has
  had 2.2 s to deliver.
  The fallback comes from
  its own copy of [nbt_sport](../../platform/sport-reader/README.md). It shares one reader lock with Boost and Torque
  and the Acceleration Timer, reads one DID at a time and
  never writes ECU settings. The S3 record carries raw replies with individual timestamps and a refusal mask.
  The page scales the four values and skips refused fields for this visit. Other reads continue.
  The RPM signal
  at nonzero engine speed and all four fallback replies still require verification on the installed DME.
  The [MEVD172 reference](https://emdzej.github.io/ediabasx-docs-sgbd/sgbd/mevd172/) is a starting point.
* Focus loss withdraws demand. Re-entry discards earlier samples and restores dashes until fresh data arrives.
  A model call already in progress may complete after focus loss. The dispatcher checks focus before continuing
  and records accepted IDs so re-entry can clear even a partially updated number. The reader exits after
  inactivity. Persistent changes are confined to `/var/opt/hmi/data/rw/Plugins/BoostSport`.

## Build and check from the repository root

Use QNX SDP 6.5 for x86, Python with Pillow, Node and the two Classic framework libraries in `local/hmi-libs`.

```sh
for style in basic gauges bars classic; do
    python -B apps/boost-sport/build.py --style "$style"
    python -B apps/boost-sport/"$style"/test_panel.py
done
node apps/boost-sport/installer/stage.js
node tools/test/sport_package.js boost-sport
npm test
```

The local package test installs and removes all eight actual files on a disposable directory using the extracted
framework libraries. The C++ tests in `tools/test/run_host_tests.sh` exercise the reader, both guards, faults and
the page lifecycle. The panel test checks the state, its single flag action and the installed images with
Pillow. In QEMU, check that the toolbar shows only the flag (Classic has no toolbar) and Back returns to Vehicle information.

Use [Apps Manager](../../manager/README.md) with `build/payload/boost-sport`. The ZIP in
`build/boost-sport/page` (Basic; `page-<style>` for the others) omits the arming marker and the Manager symbol map. Copying that ZIP alone is insufficient.

## Recovery and first hardware verification

The shared guard writes `attempt` before creating the page. After two minutes the page writes `proven` and removes
`attempt`. An unfinished attempt or a second load during the same head unit boot disables the app. An installation
proves its start once: with `proven` in place a later start writes nothing to flash, so a drive that ends within
two minutes cannot disable the app, and only the second load within one boot still does. A USB drive with
`disable_aacp.txt` vetoes loading when detected. The guard cannot prevent a first crash or a loader fault before
the guard runs.

A trial visit writes `active` before selecting any models. After 20 seconds of focused refreshes without a
failed update the page writes `displayed`, removes `active` and logs `image updates stable`. Unchanged data and
the default dashes count because they need no calls. This records a working dispatch loop, not confirmation
of pixels on screen. Leaving early removes `active` after any in-flight call returns. An interrupted trial
leaves `active` without `displayed` and disables loading on the next start. With `displayed` in place later
visits leave no marker. The guard covers early restart loops only.

A reinstall removes `proven`, `displayed` and `active` once the new files are in place and before it arms them,
so the new library proves itself. A page that keeps running from the replaced library compares the library file
with the one it was loaded from and leaves these markers alone. When that lookup fails, the page writes no proof
and tries again, and skips live updates for that visit.

A failed model update, clock or timer ends that visit. The dispatcher tries to restore dashes and dark rings
up to three times while focused. The next visit retries. After three faults live updates stop until restart.

Verify on a parked vehicle. Check startup in Manager, open the page and compare RPM, signed torque and both
temperatures against independent readings. Verify the stationary speed and the return to iDrive via Back.
Export the page and reader logs. Confirm units, byte order and nonzero RPM before relying on any reading.
Do not infer camera priority or stability from a successful build or an accepted image. Verify camera handoff
separately under controlled conditions. If a guard trips, collect the logs before considering a reinstall.
The Manager can remove the app. An interrupted first display leaves its `active` marker until a successful
reinstall.

See [LICENSE.md](LICENSE.md) for the noncommercial restriction on the linked diagnostic reader.
