<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the Battery page shows, where each value comes from and what it does not say -->

# Battery for NBT Classic

Open **Vehicle information → Battery**. The page shows how full the car's 12 V battery is, whether it is being charged
or supplies the car, its voltage and temperature, what the alternator gives and how long the parked car drew more
current than it should. It works for petrol and diesel engines and only reads.

![Battery with sample readings](../../docs/images/battery.png)

Press **Detect control units** in the Apps Manager before installing. Every engine unit that the Manager knows has these
values. Without a table only the charge is shown, because that comes from iDrive.

## What it reads

| Shown as | Source | Meaning |
|---|---|---|
| CHARGE | iDrive's car data (CDS), `sensors.battery` | the car's own estimate in percent; orange below 50 %. When iDrive has none, the last one stays, gray (Classic: `~` before it), until the head unit restarts |
| state, CURRENT | engine unit | the current at the battery's negative terminal |
| VOLTAGE, TEMPERATURE | engine unit | measured by the same sensor |
| ALTERNATOR | engine unit | what the alternator gives to the battery and the car together |
| red mark, WANTED | engine unit | the voltage that the engine unit asks of the alternator at the moment |
| DRAIN AT REST | engine unit | minutes or hours with more than 80 mA while the car was parked |

Current, voltage and temperature come from the intelligent battery sensor (IBS). Petrol engines and the D83BX7C0 diesel
give all three in one reply, `22 402B`, whose first six bytes are the temperature (signed, 0.1 °C), the voltage
(0.00025 V, from 6 V) and the current (0.08 A, from −200 A). The older diesels give them one by one through the
[temporary list](../../platform/diagnostic-list/README.md): `428D`, `4286` and `428C`. The other numbers are in
[profiles.json](../../platform/ecu-profiles/profiles.json).

The sensor counts current out of the battery as positive. [OBDb](https://github.com/OBDb) publishes replies of BMWs of
2011 to 2022. In 183 of them, from 30 models and model years, every negative current goes with 13.2 V or more and the
positive ones, but for two, with 13.5 V or less.

| Word | Current |
|---|---|
| **CHARGING** | 1 A or more into the battery |
| **SUPPLYING** | 1 A or more out of it |
| **STEADY** | less than 1 A either way |

A dash means that the value is missing, older than ten seconds or outside its range. A sensor without a value answers
with FF bytes, which count as none. The mark goes away while the engine unit wants nothing of the alternator.

## What it does not say

- **The voltage is no verdict.** While you drive, the car lets it fall towards 12 V and raises it to almost 15 V on
  purpose: it charges when you brake and spares the engine when you accelerate.
- **The charge is an estimate** of the car. After a new battery it is wrong until the battery is registered.
- **Drain at rest** is the engine unit's own history of three classes: 80 to 200 mA, up to 1 A and more. When the unit
  starts it again is not known. NONE means that no class has counted anything.
- The battery's health is not shown, because no table describes it well enough.

The page has been tried in an emulator with sample values, not in a car yet. The page log keeps the readings every half
minute, so a reading that looks wrong can be compared.

## Styles

| Basic | M Gauges |
|---|---|
| ![Basic](../../docs/images/battery.png) | ![M Gauges](../../docs/images/battery-gauges.png) |

| M Bars | Classic |
|---|---|
| ![M Bars](../../docs/images/battery-bars.png) | ![Classic](../../docs/images/battery-classic.png) |

Beside iDrive's split screen the M styles and Basic keep their left part, and Classic keeps its list. The temperature
follows iDrive's units or the choice in **OPTION > Settings**.

## Build and check

The battery is drawn by [battery.rs](art/battery.rs). From the repository root, with the framework libraries described
in [the build notes](../../platform/sport-page/README.md#build):

```sh
for style in basic gauges bars classic; do
    python -B apps/battery/build.py --style "$style"
    python -B apps/battery/"$style"/test_panel.py
done
node apps/battery/installer/stage.js
node tools/test/sport_package.js battery
npm test
sh tools/test/run_host_tests.sh
```

[Apps Manager](../../manager/README.md) stages seven files from `build/payload/battery` into
`/var/opt/hmi/data/rw/Plugins/Battery`. The plugin uses Etch 231 and menu weight 213. See
[LICENSE.md](LICENSE.md) for the reader's noncommercial terms and the Saira Condensed license.
