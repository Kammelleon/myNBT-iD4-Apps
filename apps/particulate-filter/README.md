<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the Particulate filter page shows, where each value comes from and how a regeneration is recognised -->

# Particulate filter for NBT Classic

Open **Vehicle information → Particulate filter**. The page is for diesel engines. It shows when the filter
regenerates and for how long, how full the engine control unit takes it to be, and how far the car drives between
regenerations. It only reads: it cannot start or stop a regeneration.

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

## Popup when a regeneration starts

With this app installed for a diesel, a popup tells when a regeneration starts, also while its page is not shown. It
closes by its button or after 20 seconds. The rules below are not confirmed on any car.

- A regeneration runs when bit 0 of DID 5372 is set. A unit that refuses 5372 is asked for the request (44BB, or 0404
  when that is refused too) and the temperature before the filter (44EF): both a request and at least 500 °C.
- It must hold in two readings 1.5 s apart. It is told once, and again only after 60 s of readings with neither a
  regeneration nor a request, or after the engine stood for 5 minutes.
- With the engine running the unit is looked at for up to 12 s, then left for 20 s.
- While a page of another app reads the control unit, the popup cannot read it.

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

[Apps Manager](../../manager/README.md) stages seven files from `build/payload/particulate-filter` into
`/var/opt/hmi/data/rw/Plugins/ParticulateFilter`. The plugin uses Etch 228 and menu weight 210. See
[LICENSE.md](LICENSE.md) for the reader's noncommercial terms and the Saira Condensed license.
