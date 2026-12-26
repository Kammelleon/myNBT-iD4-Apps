<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what a DID profile holds and how the profiles are generated -->

# DID profiles

The same reading has another DID, length or scale in another control unit. Boost pressure is DID 4205 at
0.078125 hPa per unit in the N55's MEVD17.2, 4A2C at 0.0390625 hPa in the Siemens MSD87 and 4841 in the diesels, at
0.091554 or 0.15259 hPa. One DID also has several meanings: 4201 is the ambient pressure of a petrol engine and the
battery voltage of a diesel. A profile names these per diagnostic table, so an app asks for `boost_abs` and the
Manager finds the DID for the car it is connected to.

- `values.json` lists the logical values, the control unit each one comes from and its `signals`: the names the control
  unit itself gives the reading, such as `pvd_w` or `RailP_pCurr`. They stay the same across a family of units, while
  the German descriptions change. Gearbox tables have no such names, so `results` lists their result names.
- A value that lies inside the reply of a job has `job` and `result` instead. The generator takes the DID and the byte
  from the job's description, and the profile gets the byte as `at`, counted from 0.
- `tables.json` lists the tables the profiles are made from. `absent` gives the reason when a table lacks a value,
  `unlisted` when a unit that detection can name has no profile, `chosen` the DID where one signal has several, and
  `indirect` the units that give their values only through the [temporary list](../diagnostic-list/README.md).
- `values.json` marks what only an engine with a particulate filter has; `filter` in `tables.json` names those engines.
- `profiles.json` is generated: per table, each value with its DID, reply length, sign, MUL, DIV, ADD and unit.

The generator converts units (bar to MPa) and stops when a table lacks a value without a reason, or when the row it
finds has another unit or a type the reader cannot decode. It never takes the next row instead. A test checks that every
engine and gearbox unit of `../ecu-identify/variants.json` has its values or a reason.

Regenerate after changing `values.json` or `tables.json`, from a folder with the tables' descriptions as
`<table>.md` files (the format of the EdiabasX SGBD reference):

```sh
python tools/profiles/make_profiles.py <folder>
```

The descriptions come from the diagnostic tables, so a profile says what the table defines, not what a given car
answers. The MEVD17.2 profile gives the same boost DIDs and scales as the Boost and torque defaults.
