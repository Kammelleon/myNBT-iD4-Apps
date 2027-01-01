<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the Modo Sovietico page shows, for which engines, and how it is built -->

# Modo Soviético

Open **Vehicle information > Modo Sovietico** on Classic iDrive. One page has the oil pressure with its lowest and highest
value, boost, rail pressure and lambda against their targets, charge air, oil and coolant temperatures, and engine speed,
road speed and torque. It only reads.

![Modo Sovietico with sample readings](../../docs/images/modo-sovietico.png)

Press **Detect control units** in the Apps Manager before installing. Without a table the page asks the engine for nothing
and shows only iDrive's values. Not confirmed in a car yet.

It has the readings of [Oil pressure](../oil-pressure/README.md) and [Tuning Health](../tuning-health/README.md), whose
documents say more about each one, and the values of [Performance](../boost-sport/README.md).

## Engines

The Manager offers the page for engines with an oil pressure sensor: N55, S55, N20 and N13. The tables are MEVD172,
MEVD172Y, N55_ALP, S55, MEVD1724 and MEVD1725. All are petrol engines, so the page has no scales for a diesel.

## What it reads

The reader's channels in their order. The DIDs are those of a late N55; other tables may have others.

| Channel | DID | Shown as |
|---|---|---|
| Boost actual and target | `4205`, `4AB0` | over the air pressure, 0–2 bar or 0–29 psi |
| Rail actual and target | `58EF`, `4AC4` | always bar, 0–200 |
| Lambda actual and target | `5889`, `5816` | 0.60–1.40 |
| Charge air | `580F` | °C or °F |
| Air pressure | `4201` | subtracted from the boost and the oil pressure |
| Oil sensor | `4425`, early N55 `4408` | °C or °F; iDrive's value while the sensor does not answer |
| Oil pressure | `586F`, absolute | over the air pressure, 0–8 bar or 0–120 psi |

Engine speed, road speed, torque, coolant and the substitute for the oil come from iDrive's car data (CDS). Their bars end
at 8000 rpm and 700 Nm. Numbers keep their value beyond the end of a bar.

The oil pressure, rail and lambda are in every round of the reader. Boost is due after 1.65 s, the oil sensor after 2 s,
charge air after 3 s and the air pressure after 10 s. A dash means missing or too old, and **n/a** means that the engine
refused the value or its table lacks it.

## What it says

- **ON TARGET** needs three complete comparisons within 0.15 bar of boost, 15 bar of rail pressure and 0.05 lambda.
  Otherwise the difference turns red, and in Classic the reading turns orange.
- **MAX** marks a boost target at the top of the engine's range. The true target may be higher, so there is no ON TARGET.
- The temperatures turn red from 60 °C for charge air, 150 °C for oil and 117 °C for coolant. In Basic and the M styles
  this is the bar, in Classic the number. These are working thresholds, not limits of the engine.
- The oil pressure has no warning. What is low depends on engine speed, load and temperature. The car's own oil warning
  stays the one to obey.
- The lowest pressure starts five seconds after the engine and counts only when the engine runs on. It is read a few times
  a second at best, so a short drop can be missed. Both extremes start afresh on each visit.

## Styles

| M Gauges | M Bars | Classic |
|---|---|---|
| ![M Gauges](../../docs/images/modo-sovietico-gauges.png) | ![M Bars](../../docs/images/modo-sovietico-bars.png) | ![Classic](../../docs/images/modo-sovietico-classic.png) |

Beside iDrive's split screen Basic and the M styles leave out the temperatures. Classic keeps every reading. Its preview
is drawn in a substitute font, as iDrive's own is no part of this project.

Basic and the M styles have the same 60 models, as many as iDrive draws on a page. To fit, every number is two images: its
last digits and what stands before them. [drawn/compact.hpp](drawn/compact.hpp) chooses them and
[art/compact.py](art/compact.py) draws them.

## Build and check

From the repository root with the usual QNX toolchain, framework libraries and Pillow installed, run

```sh
for style in basic gauges bars classic; do
    python -B apps/modo-sovietico/build.py --style "$style"
    python -B apps/modo-sovietico/"$style"/test_panel.py
done
node apps/modo-sovietico/installer/stage.js
node tools/test/sport_package.js modo-sovietico
npm test
```

`tools/test/run_host_tests.sh` runs the tests of the readings, the page and its styles. **Save logs** in the Manager
collects `modo-sovietico-page.log` and `modo-sovietico-reader.log`.

See [LICENSE.md](LICENSE.md) for the diagnostic reader's noncommercial restriction.
