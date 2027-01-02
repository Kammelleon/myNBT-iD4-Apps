<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the Particulate filter page shows, where each value comes from and how a regeneration is recognised -->

# Particulate filter for NBT Classic

Open **Vehicle information → Particulate filter**. The page is for diesel engines. It shows when the filter
regenerates and for how long, how full the engine control unit takes it to be, and how far the car drives between
regenerations. One button asks the engine control unit for a regeneration; everything else only reads.

![Particulate filter with sample readings](../../docs/images/particulate-filter.png)

Press **Detect control units** in the Apps Manager before installing. The page works with the diesel units D70BX7A0,
D72N47A0, D73N57A0, D73N57E0, D75BX7A0 and D83BX7C0. Without one of these tables it asks for nothing and shows NO
DIESEL SET.

## What it reads

All values come from the engine control unit, DDE, at address 0x12. The numbers are the same in all six tables. Five of
the units give them only through the [temporary list](../../platform/diagnostic-list/README.md).

| Shown as | DID | Signal of the unit | Meaning |
|---|---|---|---|
| state | 467E, 44C2 | `CoEOM_stOpModeAct`, `PFltRgn_stLck` | the operating mode, whose bit 1 is a regeneration, and its lock |
| SOOT (CALC.) | 44BE | `PFltLd_mSot` | grams of soot as the unit calculates them; no sensor weighs it |
| EXHAUST | 44EF | `Exh_tPFltUs` | temperature before the filter |
| PRESSURE DROP | 44F8 | `Exh_pAdapPPFltDiff` | pressure before the filter less the pressure after it |
| SINCE LAST | 44BF | `PFltRgn_lSnceRgn` | distance since the last successful regeneration |
| AVERAGE | 44C7 | `PFlt_lAvrgRgn` | the unit's own average distance between them |
| COUNT | 44B8 | `PFltRgn_ctRgnSucEEP_mp` | successful regenerations |
| KM BETWEEN REGENERATIONS | 44D1–44D5 | `PFltRgn_lSumRgnBck0_mp` to `4` | the engine's mileage at the last five, shown as the four steps |

A dash means that the value is missing, older than ten seconds or outside its range. The counters stay for fifteen
minutes. The bar of soot and the light in the filter are full at 40 g. That is the scale of the picture and no limit of
the filter.

## How a regeneration is recognised

- **It starts** when the unit says so. Hot exhaust alone never counts, because full load heats it as much.
- **It goes on** while the unit says so, or while the exhaust stays at 450 °C or more. Some units take their word back
  within a minute while the filter still burns.
- **REGENERATED** means that the distance since the last successful regeneration has started again. The unit does that
  itself, and only after a success. A second answer has to confirm it.
- **INTERRUPTED** means that the page read the exhaust below 450 °C for three minutes without that.
- **STATE NOT KNOWN** stands while the exhaust has been hot ever since the page was opened and the unit does not say
  why. It can be a load or a regeneration whose word has gone. The same holds when the exhaust temperature is missing.
- **REGENERATION LOCKED** means that the unit reports a lock, for example because of a stored fault.

The time is measured by the page while it is open and counts only while the filter was read burning. `>` before it means
that the regeneration had begun before the page saw it, or that answers were missing in between, so it took longer than
shown. After more than three minutes without an answer the page starts afresh.

## Request regeneration

The second toolbar button on the left, or **Request regeneration** below the list in Classic, opens a question. In the drawn styles the button is blue, and orange while the filter regenerates. The knob
starts on **Cancel**. After **Request**, the page ends its reader and starts `nbt_dpfreq`, which sends nothing unless
all of this holds:

- the unit is one of the six diesels above, by its own software index;
- the engine runs and the coolant is at 75 °C or more;
- the unit reports no lock, no request and no regeneration, and its fuel counter does not say due already;
- no request went out in the last ten minutes.

It then writes once, with service `2E` to `5FB4`, the unit's service record of the filter: the fuel burnt since the last
regeneration becomes 200 l. The unit takes a regeneration as due and runs it while the car drives. It does not start
at once or while parked. The program reads the counter back and never sends a second time by itself.

The record and its place are those of the table `CSF_WERTE`. The request is the one that
[hr_diesel](https://github.com/Hubert-Rybak/bmw-apps/tree/main/apps/hr_diesel) describes, MIT licence. Fuel level and
stored faults are not asked for: the question names the hot exhaust, and a unit that locks regeneration is obeyed.

## Styles

**Basic** shows the distance since the last regeneration, the four before it and three readings. **M Gauges** is a dial
of the exhaust temperature around the face of the filter. **M Bars** is the filter in section with each value where it is
measured. **Classic** is a list in iDrive's own font with the filter beside it. In split screen the page keeps its left
side. Automatic units follow iDrive, and kilometres and °C change on their own.

The filter's picture is this project's own: `art/filter.rs` renders it and `art/pack.py` writes the two images that the
build reads.

## Data and verification

The page asks its [reader](../../platform/sport-reader/README.md) for the first six values all the time, for the average
and the count once a minute and for the mileages every five minutes, and for all of them after a success. The reader
shares the MOST lock with the other Sport readers. Losing focus ends demand.

The page log `/fs/ram3/particulate-filter-page.log` holds the first raw reply per DID and refusals. It also has a line
whenever the unit's words or the state change, and every half minute, with the exhaust temperature, soot, pressure drop
and distance. Compare it with a tester during one regeneration.

## Build and installation

Use QNX SDP 6.5 for x86, the Classic libraries in `local/hmi-libs`, Python with Pillow and Node.

```sh
for style in basic gauges bars classic; do
    python -B apps/particulate-filter/build.py --style "$style"
    python -B apps/particulate-filter/"$style"/test_panel.py
done
node apps/particulate-filter/installer/stage.js
node tools/test/sport_package.js particulate-filter
npm test
sh tools/test/run_host_tests.sh
```

[Apps Manager](../../manager/README.md) stages eight files from `build/payload/particulate-filter` into
`/var/opt/hmi/data/rw/Plugins/ParticulateFilter`. The plugin uses Etch 228 and menu weight 210. See
[LICENSE.md](LICENSE.md) for the reader's noncommercial terms and the Saira Condensed license.
