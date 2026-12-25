<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- temperature sources, display ranges and offline checks -->

# Temperatures for NBT Classic

Open **Vehicle information → Temperatures**. The flag (not in Classic) requests fresh CDS readings. Back returns to Vehicle information.

![Temperatures with sample readings](../../docs/images/engine-temperatures.png)

The [Sport page](../../platform/sport-page/README.md) updates changed images every 150 ms while focused.
Each reading has its own validity check. A dash and an unlit gauge indicate missing, invalid or expired data.
Numbers remain visible outside the scale if they pass the range check. Automatic follows iDrive.
Metric shows °C and imperial shows °F.

| Reading | Source | Accepted °C | Scale °C | Red from °C |
|---|---|---|---|---|
| Coolant | CDS `engine.temperature`, member `engine` | −40 to 200 | 40–160 | 118 |
| Oil | The engine's own sensor, ECU 0x12 (table below), otherwise the same CDS property, member `oil` | −40 to 200 | 40–160 | 151 |
| Gearbox oil | ECU 0x18, DID DA12, signed big-endian word − 48 | −40 to 180 | 40–160 | 121 |
| Charge air | ECU 0x12, DID 580F, byte × 0.75 − 48 (N55; a diesel gives the reading after the intercooler) | −40 to 143 | 0–90 | 65 |

Choose the style in Apps Manager when installing the page. **Basic** is the default. It shows segmented bars
and a status beside each main temperature. On the full screen, WARM AFTER times the warm-up from the first
warming pair of coolant and oil readings: it counts up while the engine warms and holds the total once both
reach 79 °C. The clock keeps its start across leaving and re-entering the page, so the total includes time
spent on other pages; a brief loss of the pair holds the clock and only a sustained loss abandons it.
Opening the page with an already warm engine leaves a dash. While gearbox oil is below 79 °C, its change per
minute appears after 30 seconds of continuous readings.

**Classic** looks built in: three factory-style gauges with iDrive's own text, and rows beside the split screen.
**M Gauges** and **M Bars** use a 36-blade dial or bar for coolant, oil and gearbox oil.
The number is light blue below 79 °C, white when ready and red at the threshold in the table.
Charge air has a thin bar and turns red at 65 °C.
The blades round to the nearest step on the Celsius scale, including when the page shows Fahrenheit.

ENGINE combines coolant and oil. Either red reading takes precedence. Otherwise both readings must be present
and both must reach 79 °C for READY.

In split screen Basic and M Gauges keep charge air and ENGINE below the three main temperatures.
M Bars shows the three main temperatures only.

## Two oil temperatures

iDrive's value follows the gauge in the instrument cluster, which can read more than the oil has: owners of diesels saw
10 to 30 °C of difference. Temperatures shows the engine's own sensor when the table of its control unit has it:

| Engine control units | DID | What the table calls it | Conversion |
|---|---|---|---|
| N55 (MEVD17.2 with index `0F1910`, N55_ALP), N20, N13, S55, N63TU, S63TU, B38, B48, B58 | 4425 | temperature in the oil sump | signed word ÷ 10 |
| N47, N57, B47, B57 | 4517 | filtered oil temperature | word ÷ 100 − 100 |

On an F11 530d 4517 gave what ISTA shows. In replies from petrol cars 4425 is a few degrees below the general oil value
4402. Two more names in the diesel tables, 4566 and 4B60, also speak of the sump; nobody has compared them, and the scale
of 4566 has no offset, unlike its neighbours.

The oil stays blank until the sensor answers, so the gauge does not jump from one value to the other. When it says
nothing for four seconds, answers zero degrees or refuses, the page shows iDrive's value. The same happens fifteen seconds after
the last answer. The tables of the early N55 (`0F13F0`), N54 and N52 have no sump temperature, and their general oil
value is close to iDrive's. Performance and Tuning Health
show iDrive's value, so they can differ from this page.

## Data and verification

Coolant and iDrive's oil use the built-in CDS feed on any engine and expire at five seconds. They work even if the
diagnostic reader cannot start or every request is refused. The DIDs and scales of the diagnostic readings
come from the engine and gearbox control unit tables that **Detect control units** finds in the Apps Manager, or
that you choose there. A value the table lacks is never asked. Without a channels file the page uses the N55B30
MEVD17.2 and 8HP values. Gearbox DID DA12 has no vehicle reading to confirm its format or conversion.
Charge air rounds to whole degrees with ties away from zero.

The page asks its [reader](../../platform/sport-reader/README.md) for each missing value or one older than
two seconds. A reply outside the plausible range leaves the value blank and is asked again after eight
seconds, before the reader's ten-second idle exit. A value older than six seconds disappears. A refused channel
stays blank for the visit.
On entry the page clears its samples but keeps the warm-up measurement. A running reader can retain a refusal across visits.
The reader shares the MOST lock with the other Sport readers and Boost and torque. Losing focus ends demand.

Use Apps Manager to save the logs. The page log `/fs/ram3/temperatures-page.log` records CDS availability,
reader launch failures and refusals. Per channel it records the first reply and the first rejected reply of a
visit, then a reply only after a change of 5 °C and at least ten seconds since the last line, each with
monotonic milliseconds, raw unsigned payload, converted °C and acceptance. Compare cold and warm samples
with reference readings to check units and range.
The reader log `/fs/ram3/temperatures-reader.log` records the first response per channel, width, ECU, timing
and diagnostic errors. QEMU simulates CDS and S3 records without MOST.

## Build and installation

Use QNX SDP 6.5 for x86, the Classic libraries in `local/hmi-libs`, Python with Pillow and Node.

Build all four styles before staging. The default build goes to `page` and the others to `page-<style>` under `build/engine-temperatures`.

```sh
for style in basic gauges bars classic; do
    python -B apps/engine-temperatures/build.py --style "$style"
    python -B apps/engine-temperatures/"$style"/test_panel.py
done
node apps/engine-temperatures/installer/stage.js
node tools/test/sport_package.js engine-temperatures
npm test
sh tools/test/run_host_tests.sh
```

[Apps Manager](../../manager/README.md) stages seven files from `build/payload/engine-temperatures` into
`/var/opt/hmi/data/rw/Plugins/Temperatures`. The plugin uses Etch 225, menu weight 207 and the shared startup
and first-display guards. The USB marker `disable_aacp.txt` blocks loading. See [LICENSE.md](LICENSE.md)
for the reader's noncommercial terms and the Saira Condensed license.
