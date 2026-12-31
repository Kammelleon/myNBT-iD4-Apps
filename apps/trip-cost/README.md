<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- how Trip Cost works out its amounts, where the price is kept and what is not verified in a car -->

# Trip Cost for NBT Classic

Open **Vehicle information > Trip Cost** to see what the fuel of the trip costs. By [engjellavdiu](https://github.com/engjellavdiu).

![The Trip Cost page with sample values and its buttons](../../docs/images/trip-cost.png)

The page only reads from the car. It sends no diagnostic requests.

## Buttons

Turn the controller to **+** or **−** and press: the price of a litre changes by one cent and every amount follows at once.
Without a price the amounts show a dash, and the first press of either button starts at 1.50 €. The range is 0.50 to 3.00 €.

The price is in the file `price` in the app's folder, in cents, and stays there over a restart and an update. It is written
half a second after the last press, so a row of presses is one write. A page that is left before that keeps the new price in
memory and writes it on the next visit. The flag asks for fresh readings.

## Apps Manager

- **Fuel price:** the price to start with, typed as `1.45` or `1,45` and rounded to the cent. It shows the price that is on the NBT.
- **Fuel tank:** the size of the tank, for **Fill up**. **Automatic** lets the page [learn it](#size-of-the-tank).
- **Units:** kilometres and litres, or miles and gallons for the distance and the fuel used. The price is always for a litre.

## Size of the tank

iDrive does not tell how much the tank holds. On **Automatic** the page takes the highest level the fuel gauge has shown while
the page was open: from 45 litres on, and only when five readings in a row reach it. It keeps that number in the file
`fullest` over a restart and an update, and it only ever grows. **Fill up** stays a dash until then.

Open the page once after filling up. Until the tank was really full the size, and with it **Fill up**, is too small. The
gauge can also stop a few litres short of what the tank holds. A size chosen in the Apps Manager always wins.

## Amounts

| Shown | Worked out from |
| --- | --- |
| This trip | `averageConsumption2` × trip distance × price |
| Cost now, per 100 km or miles | fuel flow ÷ `driving.speedActual` × price, from 5 km/h on |
| Average, per 100 km or miles | `averageConsumption2` × price |
| Fuel used | `averageConsumption2` × trip distance |
| Per hour | fuel flow × price |
| Fill up | (size of the tank − `tanklevel` of `sensors.fuel`) × price |

The average and the distance are those of the car's second trip computer, so the page does not have to be open during the
drive, and the trip starts when that computer is reset. The program `nbt_trip` asks the cluster for the distance once per
visit and `driving.odometer` adds the kilometres after that, as in [Trip and Fuel](../trip-and-fuel/README.md#trip-distance).
The fuel flow is the change of `engine.consumption` over up to six seconds, with one microlitre per count as there.

One price counts for the whole trip, so the total is an estimate after filling up at another price on the way. The car sends
the average in tenths, which is about 1 % of the total, and the tank in whole litres.

A dash means missing or expired data. Split screen hides the fuel used, the cost per hour and **Fill up**.

## Verification

Not tried in a car yet. Compare the average, the distance and the tank with iDrive's own pages, and the total with a receipt
after a full tank. The page log `/fs/ram3/trip-cost-page.log` has the first text of each property, every saved price and the learned tank.

## Build and check

Use the QNX SDP 6.5 for x86, the Classic libraries in `local/hmi-libs`, Python with Pillow and Node.

```sh
sh tools/test/run_host_tests.sh
python -B apps/trip-cost/build.py
python -B apps/trip-cost/panel/test_panel.py
node apps/trip-cost/installer/stage.js
node tools/test/sport_package.js trip-cost
```
