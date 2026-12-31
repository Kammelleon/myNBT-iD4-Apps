<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the identification reader reads and how the Manager names the result -->

# Control unit identification

`nbt_identify` is the [Sport reader](../sport-reader/README.md) built with the table in `files.cpp`. It reads
DID F150 (the SGBD index) of the engine (12), gearbox (18), transfer case (19), DSC (29) and dynamics manager (1C).

The Manager copies it to `/fs/ram3/ecu-identify`, runs `--once <mask>` once per control unit and removes it
again. Each run takes the reader lock that the gauge pages share, so a page reading the car makes the detection
stop with a message instead of mixing replies. A unit that does not answer ends only its own run. When others answered,
it is asked once more at the end. A gearbox that is silent then too, while the engine and DSC answered, is asked a third
time. Without an answer the car counts as a manual, because every automatic has a gearbox control unit.

## Naming an index

`variants.json` maps an index to a control unit. Its rows are the UDS assignments of the diagnostic group
table T_GRTB, the same table EDIABAS uses to pick a variant SGBD from the F150 reply: the group file names a
variant SGBD and its address for each index. Every row carries the SGBD name as `table`, which links a DID
profile when `../ecu-profiles/profiles.json` defines one, plus a display `name` and the engine where the table
states it.

An index is matched only at its own diagnostic address, so a reply from the wrong unit cannot borrow another
unit's DIDs. An index the table does not list resolves to the control unit **family by address** from `units`
(engine, gearbox, transfer case, DSC, dynamics manager); the Manager shows the family and the raw index, and the
DID profile is picked by hand. The group table is older than some control unit software, so a newer car can land
on this fallback.

The two DSC rows at `0F1620` and `0F1860` keep the names `DXC_25` and `DSC_20` from the earlier list; T_GRTB
origin 1.651 calls both `DSC_25`. DSC, transfer case and dynamics manager have no DID profile, so they resolve to
a name only.

## Extending the table

`make_variants.py` lists the car control unit variants of a T_GRTB group file, one JSON row per line:

```sh
python make_variants.py <EDIABAS ECU folder, or the path to T_GRTB.PRG>
```

Add a missing row to `variants.json` when a car reports an index the table does not list, or regenerate the list
against a newer T_GRTB. The script reads the table directly; it does not invent an index.
