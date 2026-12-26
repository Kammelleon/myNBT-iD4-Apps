<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the Injectors page shows, where each value comes from and what is still open -->

# Injectors and battery for NBT Classic

Open **Vehicle information → Injectors and battery**. The page is for the N47 and N57 diesels with a DDE7. It shows how
much fuel the engine control unit adds or takes away per cylinder to run smoothly, and the state of the battery. It
only reads.

![Injectors and battery with sample readings](../../docs/images/injectors.png)

## Engines

| Table | Engines |
|---|---|
| D70BX7A0 | N47, N57 |
| D72N47A0 | N47, N57 |
| D73N57A0, D73N57E0 | N57, one N47 |
| D75BX7A0 | N47, N57 |

The five tables give these values under the same DIDs with the same scales. The control unit says itself how many
cylinders its engine has. With four, the page asks for four corrections and draws them in the middle. Until the number
has arrived, or without one, it keeps six places.

The DDE8 (D83BX7C0) has the same DIDs with another scale. It is left out, as its limits are not known.

## What it reads

| Shown as | Source | Meaning |
|---|---|---|
| Cylinder 1 to 6 | DDE `5591` to `5596`, temporary list | `FBC_qDvtCylPhys_0` to `_5`, U16 × 0.003052 − 100 mg per stroke, in the order of the cylinders |
| Number of cylinders | DDE `5956`, temporary list | `Epm_numCyl`, U8, asked until it is known |
| Battery | DDE `428D`, temporary list | U16 × 0.00025 + 6 V, measured by the battery sensor |
| Charge | DDE `4023`, byte 17 | percent, `AEPINFO2_[17]` of the job STATUS_SYSTEMCHECK_AEP_INFO_2, once a minute |
| Speed, Coolant | iDrive (CDS) | road speed is read as well, to know that the car stands |

`5570` to `5575` hold the correction in firing order and are not used.

## Limits

The orange notches are at +4 and −5 mg per stroke, read off the dashed lines of ISTA's display for an N57, so they are
close but not exact. The N47 has the same displacement per cylinder and gets the same limits; nobody has compared them
with ISTA yet. The grey notches at ±2 are a rule of thumb. A value turns orange only between 600 and 1000 rpm in a
standing car. Below 70 °C the page says that the engine is cold.

## A value inside a longer reply

The DDE7 refuses single measurements but answers the block `4023` directly. `platform/sport-reader` therefore takes a
value from inside a longer reply when the channels file says `at=<n>`. A block without a usable answer costs only its
own turn, and after three of them between good lists it stays off. Channels without `at=` work as before.

## State

| Checked | How |
|---|---|
| `5591` to `5596`, `428D` and coolant through the head unit | F31 330d (11/2014, N57, D70BX7A0, NBT_I14472A), ignition on, engine off: the released reader with these channels answered all of them through the list |
| Cylinder order, byte 17 | the same car through the OBD port with another program |
| Four cylinders, limits, ages, a value inside a block | host tests in `readings/` and `platform/sport-reader/` |
| Description, images, split screen | `classic/preview.py` |
| `5956` and the charge through the head unit, any N47, the QNX build, the installer on a car | open |

## Build

```sh
python -B apps/injectors/build.py --style classic
node apps/injectors/installer/stage.js
```

The plugin uses Etch 229 and menu weight 211. See [LICENSE.md](LICENSE.md) for the reader's noncommercial terms.
