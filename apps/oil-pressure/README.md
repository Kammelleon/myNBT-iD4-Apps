<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the Oil pressure page shows, for which engines, and what it does not say -->

# Oil pressure for NBT Classic

Open **Vehicle information → Oil pressure**. The page shows the engine oil pressure above the air around the car, its lowest and
highest value since the page was opened, the oil temperature and the engine speed. It only reads.

![Oil pressure with sample readings](../../docs/images/oil-pressure.png)

Press **Detect control units** in the Apps Manager before installing. Not confirmed in a car with this page yet.

## Engines

| Engine | Table |
|---|---|
| N55 | MEVD172 (index `0F13F0`), MEVD172Y (`0F1910`), N55_ALP |
| S55 | S55 |
| N20, N13 | MEVD1724, MEVD1725 |

These engines have a pressure sensor. N47, N57, N54, N63 and S63 have only a switch, or their tables do not say what is
fitted, so the Manager does not offer them. The reasons are in
[tables.json](../../platform/ecu-profiles/tables.json).

## What it reads

| Shown as | Source | Conversion |
|---|---|---|
| pressure, Lowest, Highest | `586F`, absolute oil pressure, less `4201`, the air pressure | signed word in hPa; word × 0.0390625 hPa |
| Engine oil | the engine's oil sensor, `4425` or on the early N55 `4408`; iDrive's value while it does not answer | signed word ÷ 10 °C |
| Engine speed | iDrive | |

Public recordings of an M2, an M3 and a 3 Series have `586F` at 1.0 bar with the engine off, which is the air pressure, and
between 2.8 and 5.4 bar with it running. So the value is absolute.

## What it does not say

- There is no warning and no limit. What is low depends on engine speed, load and oil temperature, and the engine unit lowers
  the pressure on purpose to save fuel. The car's own oil warning stays the one to obey.
- The pressure is read about three times a second. A shorter drop can be missed.
- The lowest value starts five seconds after the engine, because the pressure has to build up first. It counts only when
  the engine runs on for a few seconds, because the pressure falls before an engine is reported to stand.
- **Target** is the pressure that the engine unit asks for (`5862`), shown as a number and as one red tile on the dial
  or bar. It counts from zero, as the sensor does (seen on an N20), so the air pressure is taken off it too. A table
  without it shows a dash.

**Save logs** in the Manager collects the values every ten seconds.

## Styles

| M Gauges | M Bars | Classic |
|---|---|---|
| ![M Gauges](../../docs/images/oil-pressure.png) | ![M Bars](../../docs/images/oil-pressure-bars.png) | ![Classic](../../docs/images/oil-pressure-classic.png) |

The scale ends at 8 bar or 120 psi, which is no limit of the engine.
Beside iDrive's split screen the M styles keep the three pressures.

## Build and check

From the repository root with the usual QNX toolchain, framework libraries and Pillow installed, run

```sh
for style in gauges bars classic; do
    python -B apps/oil-pressure/build.py --style "$style"
    python -B apps/oil-pressure/"$style"/test_panel.py
done
node apps/oil-pressure/installer/stage.js
node tools/test/sport_package.js oil-pressure
npm test
```

`tools/test/run_host_tests.sh` runs the tests of the readings, the page and its styles.
