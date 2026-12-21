<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- temperature sources, display ranges and offline checks -->

# Temperatures for NBT Classic

Open **Vehicle information → Temperatures**. The flag requests fresh CDS readings. Back returns to Vehicle information.

![Temperatures with sample readings](../../docs/images/engine-temperatures.png)

The [Sport page](../../platform/sport-page/README.md) updates changed images every 150 ms while focused.
Each reading has its own validity check. A dash and an unlit gauge indicate missing, invalid or expired data.
Numbers remain visible outside the scale if they pass the range check. iDrive selects °C or °F.

| Reading | Source | Accepted °C | Scale °C | Red from °C |
|---|---|---|---|---|
| Coolant | CDS `engine.temperature`, member `engine` | −40 to 200 | 40–160 | 118 |
| Oil | Same CDS property, member `oil` | −40 to 200 | 40–160 | 151 |
| Gearbox oil | ECU 0x18, DID DA12, signed big-endian word − 48 | −40 to 180 | 40–160 | 121 |
| Charge air | ECU 0x12, DID 580F, byte × 0.75 − 48 | −40 to 143 | 0–90 | 65 |

Coolant, oil and gearbox oil each have a 36-blade dial. The number is light blue below 79 °C, white when
ready and red at the threshold in the table. Charge air has a thin 24-blade bar and turns red at 65 °C.
The blades round to the nearest step on the Celsius scale, including when the page shows Fahrenheit.

ENGINE combines coolant and oil. Either red reading takes precedence. Otherwise both readings must be present
and both must reach 79 °C for READY. WARM-UP measures minutes and seconds from the first observed warming
pair to the end of warming on this visit. A missing pair resets it. Opening the page already warm leaves a
dash, as does a duration over 99:59. This measurement starts with the observed samples, independent of ignition.
While the gearbox is warming, a signed rate in °C/min or °F/min appears after 30 seconds of continuous readings. It uses
successive sample windows of at least 30 seconds and hides rates outside ±99.9 displayed degrees per minute.

In split screen the charge air number and ENGINE sit below the three dials. The charge air bar,
warm-up time and gearbox rate are hidden.

## Data and verification

Coolant and oil use the built-in CDS feed on any engine and expire at five seconds. They work even if the
diagnostic reader cannot start or both requests are refused. The DIDs and scales of the two diagnostic readings
come from the engine and gearbox control unit tables that **Detect control units** finds in the Apps Manager, or
that you choose there. A value the table lacks is never asked. Without a channels file the page uses the N55B30
MEVD17.2 and 8HP values. Gearbox DID DA12 has no vehicle reading to confirm its format or conversion.
Charge air rounds to whole degrees with ties away from zero.

The page asks its [reader](../../platform/sport-reader/README.md) for each missing value or one older than
two seconds. A reply outside the plausible range leaves the value blank and is asked again after eight
seconds, before the reader's ten-second idle exit. A value older than six seconds disappears. A refused channel stays blank for the visit.
On entry the page clears its samples. A running reader can retain a refusal across visits.
The reader shares the MOST lock with the other Sport readers and Boost and torque. Losing focus ends demand.

Use Apps Manager to save the logs. The page log `/fs/ram3/temperatures-page.log` records CDS availability,
reader launch failures and refusals. Per channel it records the first reply and the first rejected reply of a
visit, then a reply only after a change of 5 °C and at least ten seconds since the last line, each with
monotonic milliseconds, raw unsigned payload, converted °C and acceptance. Compare cold and warm samples with reference readings to check units and range.
The reader log `/fs/ram3/temperatures-reader.log` records the first response per channel, width, ECU, timing
and diagnostic errors. QEMU simulates CDS and S3 records without MOST.

The default build uses `--design dials`. With `--design bars`, the same readings appear on thin blade bars.
The second package goes to `page-bars`. Run `python -B -W error bars/test_panel.py` from this app's folder.

## Build and installation

Use QNX SDP 6.5 for x86, the Classic libraries in `local/hmi-libs`, Python with Pillow and Node.

```sh
python -B apps/engine-temperatures/build.py
python -B apps/engine-temperatures/panel/test_panel.py
node apps/engine-temperatures/installer/stage.js
node tools/test/sport_package.js engine-temperatures
npm test
sh tools/test/run_host_tests.sh
```

[Apps Manager](../../manager/README.md) stages seven files from `build/payload/engine-temperatures` into
`/var/opt/hmi/data/rw/Plugins/Temperatures`. The plugin uses Etch 225, menu weight 207 and the shared startup
and first-display guards. The USB marker `disable_aacp.txt` blocks loading. See [LICENSE.md](LICENSE.md)
for the reader's noncommercial terms and the Saira Condensed license.
