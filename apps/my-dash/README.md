<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- one page of engine, temperature and fuel values, with buttons for the engine map, exhaust flap, cooling and AWD mode -->

# My BMW

**Vehicle information > My BMW** shows boost, rail pressure, lambda, oil pressure (petrol) or filter soot (diesel),
temperatures, fuel and battery on one page. By [Elektrik1](https://github.com/Elektrik1).

![The My BMW page with sample values and its buttons](../../docs/images/my-dash.png)

## Petrol and diesel

The page follows the engine control unit table chosen in the Apps Manager. Tested only on an N55 (F30 335i xDrive);
other petrol engines and all diesels are untested.

| | Petrol | Diesel |
| --- | --- | --- |
| Third value in the top row | oil pressure | particulate filter soot in grams, bar to 40 g |
| Boost bar | 0 to 1 bar | 0 to 2.5 bar |
| Rail bar | 0 to 200 bar | 0 to 2500 bar |
| Lambda bar | 0.7 to 1.3 | 1 to 5 |
| Map and exhaust flap buttons | only if **MHD+ is flashed** is chosen | never |
| Cooling button | only if **MHD+ with maximum cooling** is chosen | never |
| Battery voltage | from the battery sensor, where the table has it | DID `4201`, scale checked against `D72N47A0` only |
| Lambda target, coolant target | shown (coolant target with `MEVD172Y`, `MEVD1724`, `MEVD1725`, `N55_ALP`, `S55` and `S63TU_R0` only) | the tables have none |

![The page of a diesel with sample values](../../docs/images/my-dash-diesel-automatic-awd.png)

> [!IMPORTANT]
> The buttons work only with tuning tools that are already flashed to the car. The values need neither tool.
>
> | Button | Needs | Steps through |
> | --- | --- | --- |
> | Exhaust flap | **MHD+** in the engine control unit | open, closed, automatic |
> | AWD mode | **xDelete Live** in the transfer case | 4WD, Sport, 2WD |
> | Map | **MHD+** in the engine control unit | 1, 2, 3, 4; only while the car stands still |
> | Cooling | an **MHD+** tune that has maximum cooling | maximum, normal; maximum only with the engine running |

> [!WARNING]
> The AWD button also works while driving, as xDelete Live does. In 2WD only the rear wheels are driven and stability
> control may be reduced. Try every button with the car parked first.
>
> A map for better fuel than you have in the tank can damage the engine. Know what is in each of your four maps before
> you press the map button. Maximum cooling is loud and loads the battery: set it back to normal afterwards.

## Installing

1. Connect in the Apps Manager and let it detect the control units.
2. Under the control unit tables, choose **MHD+ is flashed** and **xDelete Live is flashed** if your car has
   them. MHD+ stands for two buttons: map and flap. Choose **MHD+ with maximum cooling** only when MHD itself
   shows a cooling option for your car. All are off by default. A button that is off is left out of the page, its symbol too.
3. **Detect control units** finds a manual gearbox by itself and sets the gearbox table to **Manual gearbox**
   (also choosable by hand). Charge air then takes the place of the gearbox temperature, with a bar of 0 to 90 °C,
   red from 65 °C, and three coloured lines take the place charge air leaves.
4. Install, then restart the head unit.

The units follow iDrive, or are always metric or imperial: **Units** in the Apps Manager, later **OPTION > Settings >
Units** on the NBT. In imperial units a diesel's rail pressure is in thousands of psi.

To change a choice later, install the app again with the other one.

Before you uninstall the app, set the flap to automatic, the cooling to normal and the drive to 4WD. MHD+ shows that a flap setting stays
active after the engine was restarted, and without the page only MHD+ and xDelete Live can change them back.

## Buttons

A press picks the next setting; the page sends it 1.5 seconds after the last press, so two quick presses skip one. The
icons above the boost bar show the setting on its way with an arrow and then the result:

- **Drive:** what the transfer case reports. A change is sent only with the engine running and a known mode, and counts
  as done once the transfer case reports the new mode.
- **Flap:** the engine control unit reports open or closed but not who set it. **FORCED** means that the unit took the
  command of this page. A flap set with MHD+ itself shows as plain open or closed.
- **Map:** the lit number is the map that the engine control unit reports. It is read when the page opens and after a
  change of this page, so one made with the steering wheel buttons shows once the page is opened again. Without a
  MultiMap there are no numbers and the button sends nothing. A car that starts to roll takes the change back and shows
  **STOP CAR**. The map can be read on an N55 with engine unit `0F1910` only; on others the lit number is the last one
  accepted from this page, none at first.
- **Cooling:** the fan is lit with **MAX** once the engine control unit accepted it. How fast the fan and the pump run
  is not read.
- **FAILED** and **ENGINE OFF** stay for six seconds. The reason is in the app's log.

The program `nbt_switch` sends one command and does not repeat it. The values pause for a few seconds meanwhile.
The requests for the map and the flap were recorded from MHD on an N55 with a MultiMap. Those for the cooling are the ones
of the [MHD app](../mhd/README.md): the button said FAILED on that car, whose MHD shows no cooling option, and nobody has
confirmed them elsewhere. When the engine unit does not answer the memory reads, the page falls back to the last accepted map.

| Command | Control unit | Request |
| --- | --- | --- |
| Map 1 to 4 | engine, `12` | `2F 01 00` to `2F 01 03` |
| Read the active map | engine, `12` | `23 24 8F E8 00 45 00 01`: 0 to 3; `... 4B ...` is 0 without a MultiMap |
| Flap automatic, open, closed | engine, `12` | `2F 02 00`, `2F 02 01`, `2F 02 02` |
| Cooling normal, maximum | engine, `12` | `2F 03 00`, `2F 03 01` |
| 4WD, 2WD, Sport | transfer case, `19` | `31 01 F0 0A 09 C4`, `C5`, `C6` |
| Read the mode | transfer case, `19` | `22 40 0B`, byte 10 of 20: 0 4WD, 1 2WD, 2 Sport |

## Values

Boost and lambda are read in every round, the others every few seconds up to once a minute. The mark on the boost bar
that stays for two seconds is the peak.

| Value | Source |
| --- | --- |
| Boost, rail pressure, lambda and their targets, charge air, oil | engine control unit, from the detected table |
| Gearbox oil, automatic only | gearbox control unit, from the detected table |
| Oil pressure and its target | engine control unit: every table that has a pressure sensor, such as `MEVD1724` (N20) |
| Coolant target, exhaust flap | engine control unit, only with the table `MEVD172Y` (N55); coolant target also with `MEVD1724` (N20), `MEVD1725`, `N55_ALP`, `S55` and `S63TU_R0` |
| Battery voltage on petrol | engine control unit: `402B` of the detected table, `586A` with `MEVD172Y` and `S63TU_R0` |
| Filter soot and battery voltage on a diesel | engine control unit, from the diesel table |
| Coolant, cabin, tank, range, consumption, battery charge | iDrive's car data (CDS) |

A value the car does not have shows a dash. 