<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the Cylinder balance page shows, where each value comes from and what it does not say -->

# Cylinder balance for NBT Classic

Open **Vehicle information → Cylinder balance** while the car stands with its engine idling. The page shows one bar per
cylinder, so that a cylinder which works differently from the others stands out. It only reads.

![Cylinder balance with sample readings of a six-cylinder diesel](../../docs/images/cylinder-balance.png)

Press **Detect control units** in the Apps Manager before installing. Not confirmed in a car with this page yet.

## What it reads

| Engine | Shown | Source |
|---|---|---|
| Diesels N47, N57, B47, B57 (six DDE tables) | **Fuel correction**, mg per stroke: what the engine unit adds to a cylinder (+) or takes away (-) to run smoothly | `5591` to `5596`, the unit's own values in the order of the cylinders; `5956` for their number |
| N55, S55, N20, N13, N63TU, S63TU (see below) | **Rough running** of a cylinder, 1/s² | `4A30` to `4A35`, `4A43` to `4A46` |
| N54, N52, N63 before the TU | **Rough running** of a cylinder, µs | the same DIDs with another scale |

**S63TU: which value is which cylinder is a guess.** This engine has a second engine unit (address `13`). The page reads
cylinders 1, 4, 3, 2 from the first and 5, 8, 6, 7 from the second under `4A30`, `4A34`, `4A32`, `4A35`, after the
order its table gives for knock and ignition. A 2015 M5 showed all eight values; the numbers were not checked. Before
you replace a part, check the cylinder with BMW's diagnosis.

The petrol tables count these values in the firing order or by another number. The generator of
[the profiles](../../platform/ecu-profiles/README.md) sorts them by cylinder and stops when they do not match the firing
order. The unit of a V12 (N74) sees only half of the engine, and the tables of B38, B48 and B58 do not say how many
cylinders there are, so these engines are left out.

A diesel table describes six cylinders for every engine. The page asks how many there are and shows nothing before it
knows.

## How to read it

- The numbers are the mean of the last sixteen readings, about half a minute. They start afresh with every idle, because
  readings from different speeds cannot be compared. The first three seconds are left out.
- The bars share one scale, which grows when a reading needs it. The scale is written beside them.
- **Only at idle**: the car moves or the engine runs faster than 1300 rpm. **Engine cold**: below 60 °C; the values still
  change while the engine warms up.
- There is no limit and no warning. BMW's limits depend on the engine, the amount of fuel and the temperature, and none was
  found that belongs to these values. A cylinder that differs every time is a reason to have it looked at. The cause can be
  the injector, but also ignition, compression, a leak or the sensor wheel.
- Beside the split screen the page names the cylinder that is farthest from zero.

**Save logs** in the Manager collects the means every ten seconds with engine speed and coolant temperature.

The idea and the first readings from a car, an F31 330d, came from [Matthias](https://github.com/mschoepf1-art).

## Build and check

From the repository root with the usual QNX toolchain, framework libraries and Pillow installed, run

```sh
python -B apps/cylinder-balance/build.py
python -B apps/cylinder-balance/classic/test_panel.py
node apps/cylinder-balance/installer/stage.js
node tools/test/sport_package.js cylinder-balance
npm test
```

`tools/test/run_host_tests.sh` runs the tests of the readings, the page and its words.
