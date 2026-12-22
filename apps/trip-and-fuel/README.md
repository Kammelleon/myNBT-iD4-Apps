<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- display units, CDS limits and the cluster's trip distance and verification of the Trip and Fuel page -->

# Trip and Fuel for NBT Classic

Open **Vehicle information > Trip and Fuel**. Press the flag (not in Classic) to request fresh readings or Back to return.
The page uses CDS on any engine. When CDS gives no road speed, its copy of the standard reader asks the engine
control unit, with the tables chosen in Apps Manager.
The trip distance is not in CDS, so a second program, `nbt_trip`, asks the instrument cluster for it.

## Readings

Choose [Basic](basic) (the default), [M Gauges](gauges), [M Bars](bars) or [Classic](classic) in Apps Manager.
Each style has its own package. To change styles, install the other package.

Basic shows consumption and tank level on two bars. In full screen the consumption bar lights blue
up to the trip average and white above it when both readings are available while moving.
M Gauges uses a consumption dial. M Bars puts range and tank above current consumption.
Classic looks built in: factory-style gauges for consumption and fuel, with range, average and trip in iDrive's own font.
It leaves out average speed, both temperatures and the battery. Its scales run evenly in the unit shown.
In full screen a white mark below the consumption bar shows the trip average when the fill passes it.
The bottom row keeps average consumption, average speed (not in Classic) and trip distance even in split screen.

A dash means missing, invalid or expired data. Each visit starts empty. Road speed expires at 2.2 seconds, the latest
counter sample at 1.5 seconds. The other fields expire at 5 seconds. Both averages use the second trip computer
value. **TRIP** shows the distance since that computer was reset. Opening the page does not reset it.

Split screen hides outside temperature, battery charge and cabin temperature.
Basic also hides average speed and the reserve flag.
Automatic units follow iDrive's separate distance, fuel and temperature settings. The page converts the averages
from the units reported by the car. Fuel economy can be in L/100 km, UK or US mpg, or km/L. With mpg the tank
and hourly flow also use the corresponding gallons. Average consumption stops at 99.9 in the selected unit.

| CDS property | Accepted values and display |
| --- | --- |
| engine.consumption | Whole counts from 0 to 65535. Rates up to 999.9, with the dial full at 20 L/h or 20 L/100 km. |
| driving.speedActual | 0 to 400 km/h. The rate needs fresh speed even at a stop. |
| sensors.fuel | Range 0 to 3000 km, level 0 to 99 L, reserve flag 0 or 1. |
| driving.averageConsumption | averageConsumption2 from 0 to 99.9 in its reported unit. |
| driving.averageSpeed | averageSpeed2 from 0 to 400 in its reported unit, rounded to whole speed units. |
| driving.odometer | 0 to 999999 whole km. Not shown: it moves the trip distance on during a visit. |
| sensors.temperatureExterior | -60 to 70 degrees Celsius. Light blue at or below 3 degrees. |
| sensors.battery | 0 to 100 percent starter battery charge. 255 means unavailable. |
| sensors.temperatureInterior | -60 to 90 degrees Celsius. |

The counter requests one sample per second. The calculation follows the phone trip overlay at its default
fuel scale. Across the latest six samples, each increase wraps modulo 65536. After at least two seconds,
the sum divided by elapsed seconds and multiplied by 0.0036 gives L/h, assuming one microlitre per count.
From 5 km/h the page divides L/h by speed and multiplies by 100 for L/100 km. A bad sample, a gap of more
than 1.5 seconds, a step above 150 L/h (allowing 300 ms of jitter) or a step over 60000 counts restarts the window.
The M Gauges dial follows litres consumed, so the mpg and km/L marks decrease clockwise. The white blade shows
the current rate and a light blue triangle marks the average while moving with both readings available.

## Trip distance

After the first panel of each visit the page starts `nbt_trip`. It registers as a MOST client, sends one Get for
BordcomputerTravelData (E0/00 function 511) to the cluster at 0101 and exits with the answer. This is the function
behind iDrive's own trip computer page. Without an answer it asks again after two seconds, three times at most,
and it never runs longer than 15 seconds. Nothing is sent while the page is closed.

The big-endian answer holds a zero word, hours, minutes (one byte), whole kilometres and a word of unknown meaning.
FFFE and FFFF count as missing. The program leaves `T1 <monotonic_ms> <km>` in `/fs/ram3/trip-and-fuel-distance`.
The page accepts only a record written since the visit began and then adds the kilometres the odometer gains.
Without an answer the distance stays a dash. The result or the reason goes to `/fs/ram3/trip-and-fuel-reader.log`.

The tank bar has a fixed 0 to 80 L scale, because the tank capacity is unknown.
Basic marks the first five segments in red. In M Gauges and M Bars the fuel number turns red, in Classic orange, at 10 L
or less, even when the display uses gallons.
The reserve flag adds **RESERVE** next to the level, except in Classic.
Range comes directly from CDS.

## Verification

The odometer and cabin temperature have no vehicle samples yet. Kilometres and degrees Celsius are assumptions.
Compare the distance with iDrive's trip computer page.
Check the counter scale against measured consumption and confirm the average speed unit, battery percentage,
reserve flag, ranges and update intervals. The page log at `/fs/ram3/trip-and-fuel-page.log` records the first
complete text for each additional property per load except the odometer, including the average unit codes, plus speed
availability, GET timeouts and silent properties after a visit of at least ten seconds. Compare these readings with the
instruments. A single counter value cannot establish the fuel scale.

The [Sport page](../../platform/sport-page/README.md) provides the 150 ms refresh, startup guard and first
display proof. The plugin uses Etch 223 and installs in `/var/opt/hmi/data/rw/Plugins/TripAndFuel`.
See [LICENSE.md](LICENSE.md) for Saira Condensed and the noncommercial terms of the two programs.

## Build and check

Use QNX SDP 6.5 for x86, the Classic libraries in `local/hmi-libs`, Python with Pillow and Node.
Run the host suite in `tools/test/run_host_tests.sh` and these commands from the repository root.

```sh
python -B apps/trip-and-fuel/build.py
python -B apps/trip-and-fuel/build.py --style gauges
python -B apps/trip-and-fuel/build.py --style bars
python -B apps/trip-and-fuel/build.py --style classic
python -B apps/trip-and-fuel/basic/test_panel.py
python -B apps/trip-and-fuel/gauges/test_panel.py
python -B apps/trip-and-fuel/bars/test_panel.py
python -B apps/trip-and-fuel/classic/test_panel.py
node apps/trip-and-fuel/installer/stage.js
node tools/test/sport_package.js trip-and-fuel
npm test
```

In Classic QEMU, simulate driving, a stop, reserve and missing values through the CDS callbacks.
Check the digits and the dial and tank bar against the installed images, then leave with Back and reopen the page.
