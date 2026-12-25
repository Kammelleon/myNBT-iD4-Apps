<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- interpreting the Health comparisons and checking their sources -->

# Tuning Health

Open **Vehicle information > Health** on Classic iDrive. The DIDs and scales come from the engine control unit table
that **Detect control units** finds in the Apps Manager, or that you choose there. Values the table lacks show as
unavailable. Without a channels file the page uses the N55B30 MEVD17.2 values.

![Health with sample readings](../../docs/images/tuning-health.png)

Choose the style in Apps Manager when installing the page. **Basic** is the default. Its 30 segments show
the actual reading and a white marker shows the target. On the full screen, DIFF shows actual minus target,
calculated before rounding. Boost DIFF uses absolute pressures and can remain available without ambient pressure.

**M Gauges** shows the actual value in the center of each dial and the target below it. A white leading blade
shows the reading on a 36-blade scale. A red triangle on the rim marks the target. **M Bars** uses a slanted
red line. The markers stop at the scale ends.
**Classic** looks built in: a silver bar with a white target tick for each pair, in iDrive's own font.
Boost spans 0–2 bar (0–29 psi), rail pressure 0–200 bar and lambda 0.60–1.40. The numbers keep their
decoded values beyond the scale. Boost and lambda use hundredths below 10 and whole units from 10 up.

A diesel has its own scales: 0–3 bar (0–43.5 psi), 0–2500 bar and lambda 1–4. The page knows it by its rail pressure
channel, which reaches 3000 bar. Its lambda has no target. The warnings and the summary below are a petrol engine's, so a
diesel shows the differences without a verdict.

A warning appears when the pair differs by more than 0.15 bar for boost, 15 bar for rail pressure or 0.05 for
lambda. Basic turns the bar and difference red. Its summary requires three complete comparisons. A boost target
at the encoding ceiling prevents an ON TARGET verdict. Both M styles turn the actual number red.
Split screen hides the three temperatures, except in Classic.

The temperature bars in Basic and M Gauges have midpoints at 40 °C for charge air and 90 °C for oil and
coolant. Temperature warnings start at 60 °C for charge air, 150 °C for oil and 117 °C for coolant. These
working thresholds do not establish safe operating limits. Automatic follows iDrive for temperature and
boost pressure independently. Metric uses °C and bar, imperial uses °F and psi. Rail pressure stays in bar.
The scales and thresholds use the original metric readings.

## Signals and precision

The table shows the N55. Other units use other DIDs and scales, taken from their own table: a diesel's charge air is the
reading after the intercooler, and the Siemens units give the pressure before the throttle as boost. The DDE7 diesels
give their values through a [temporary list](../../platform/diagnostic-list/README.md). The Manager says when a detected
unit has no values.

| Reading | Source | Decoding and display |
|---|---|---|
| Boost actual | DME `4205` | U16 × 0.078125 hPa absolute, measured before the throttle |
| Boost target | DME `4AB0` | U16 × 0.0390625 hPa absolute |
| Ambient | DME `4201` | U16 × 0.0390625 hPa absolute, polled every 10 s at nominal cadence |
| Rail actual and target | DME `58EF` and `4AC4` | U16 × 0.005 bar, filtered actual, rounded to whole bar |
| Lambda actual and target | DME `5889` and `5816` | U16 ÷ 4096, rounded to 0.01 |
| Charge air | DME `580F` | U8 × 0.75 − 48 °C, rounded to 1 °C |
| Oil | DME `4517` in the diesels, `4425` in the petrol engines whose table has it, otherwise CDS | Rounded to 1 °C, accepted from −40 to 200 °C |
| Coolant, and oil without the sensor | Page `SportData` | Independent CDS validity bits and whole °C, accepted from −40 to 200 °C |

Boost subtracts cached ambient pressure and displays gauge pressure to 0.01 bar. Warnings use the unrounded
pressure, rail and lambda readings. At `4AB0` raw 65535, **MAX** marks the 2559.96 hPa absolute encoding ceiling.
The warning then compares the actual pressure with that ceiling. The true request may be higher.

The displayed precision describes rounding. Signal accuracy depends on the DME, sensors, calibration and filtering.
The slow diagnostic link gives a sustained-load and thermal view. A drive with a passenger observing and a faster
independent log can check firmware support, the boost ceiling, agreement under load, the effective sample cadence
and readability. Short pressure or mixture excursions can fall between polls. These readings cannot certify a tune.

## Sampling and expiry

The [Sport page](../../platform/sport-page/README.md) updates changed images every 150 ms. Its
[reader](../../platform/sport-reader/README.md) requests one DID at a time from ECU 0x12, at least
250 ms apart. Rail and lambda stay in rotation. Boost channels become due 1.65 s after each reply,
charge air after 3 s, the oil sensor after 2 s and ambient after 10 s. Actual intervals include reader rotation and response time.

A dash means missing, invalid or expired. Boost actual and target expire after 5 and 7.5 s respectively,
ambient after 30 s, rail after 3.75 and 5 s, lambda after 3.75 and 7.5 s and charge air after 10 s.
Warnings require fresh replies at most 600 ms apart. A refused DID shows **n/a** for the visit.
A reader still running on re-entry retains its refusals. Positive samples start afresh on each visit.

The oil comes from the engine's own sensor when the table of its control unit has it, as in
[Temperatures](../engine-temperatures/README.md#two-oil-temperatures). It stays blank until the sensor answers. When it says
nothing for four seconds, answers zero degrees or refuses, the page shows iDrive's value. The same happens fifteen seconds
after the last answer. A reading of the sensor expires after 6 s.

Coolant and iDrive's oil use the page's CDS temperature parser and validity flags. The screen subscribes once via
the timestamped feed for `engine.temperature` so it can expire each reading after 3 s. The default page
display would retain it for 5 s. A missing or invalid field clears immediately.

## Checking signals

Boost target, both rail pressures, both lambda readings and charge air need vehicle verification.
Boost actual and ambient use the Boost and torque conversions. Coolant and iDrive's oil use Performance's CDS fields.
Check firmware support and scaling against an independent log before interpreting the comparisons.

Use Apps Manager to save `tuning-health-page.log` and `tuning-health-reader.log`. The page records the
first complete temperature message, silence, refusals and each DID's first sample and subsequent samples
at least 10 s apart. Each line gives monotonic milliseconds, raw value, decoded units and running raw
minimum and maximum since plugin load. Pressure units for boost and ambient are 5/128 hPa, rail units
are 0.005 bar, lambda units are 1/4096 and charge air units are quarter degrees Celsius.
The reader records the first raw value, ECU, width and response time per DID and reports negative replies.

## Build and check

Use QNX SDP 6.5 for x86, Python with Pillow, Node and the Classic framework libraries in `local/hmi-libs`.
Run from the repository root.

Build all four styles before staging. The default build goes to `page` and the others to `page-<style>` under `build/tuning-health`.

```sh
for style in basic gauges bars classic; do
    python -B apps/tuning-health/build.py --style "$style"
    python -B apps/tuning-health/"$style"/test_panel.py
done
node apps/tuning-health/installer/stage.js
node tools/test/sport_package.js tuning-health
npm test
tools/test/run_host_tests.sh
```

Use [Apps Manager](../../manager/README.md) with `build/payload/tuning-health`.
See [LICENSE.md](LICENSE.md) for the diagnostic reader's noncommercial restriction.
