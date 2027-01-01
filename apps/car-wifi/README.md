<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the Car Wi-Fi page shows, where it comes from and how to build it -->

# Car Wi-Fi for NBT Classic

Open **Vehicle information → Car Wi-Fi**. The page shows what a phone or laptop needs to join the head unit's own Wi-Fi,
the one that Android Auto and CarPlay make for wireless use.

![Car Wi-Fi with a made-up network](../../docs/images/car-wifi.png)

How to use it from a phone or computer: **[Connect without a cable](../../docs/CONNECT-OVER-WIFI.md)**. On a real head unit,
from before the page had the code:

![Car Wi-Fi in a car, name and password covered](../../docs/images/car-wifi-in-car.jpg)

| Row | Meaning |
|---|---|
| Name, Password | the network and its password; the password stays the same after a restart |
| Address | where the Apps Manager and the phone project's web page find the head unit in that network |
| Wi-Fi | **On**, **Off**, **On, port 8000 is off** or **Not set up** |

While the Wi-Fi is on, the page also shows a QR code: point the phone's camera at it to join without typing. The page draws
the code itself. The split screen has no room for it, and neither has a very long name with a very long password.

- **Not set up**: the head unit never had a Wi-Fi of its own. Set up wireless CarPlay or Android Auto first.
- **On, port 8000 is off**: tick **Enable SSH and SFTP on port 8000** in the phone project's Developer Options.
- On an Android phone turn Bluetooth off first. During wireless Android Auto the head unit does not pass port 8000 on.
- **Anyone in the car can read the password.** Uninstall the page when it is no longer needed.

The page reads `/fs/ram3/nbt-wifi-ap`, which exists while the Wi-Fi is on, or else `wifi.ap` in the phone project's folder,
every two seconds. It changes nothing, asks no control unit and writes neither the name nor the password to its log. A name
or password of more than 24 characters does not fit, and the page says so.

## Build and checks

From the repository root with QNX SDP 6.5, the Classic libraries in `local/hmi-libs`, Pillow and Node, run

```sh
python -B apps/car-wifi/build.py
python -B apps/car-wifi/panel/test_panel.py
node apps/car-wifi/installer/stage.js
node tools/test/sport_package.js car-wifi
npm test
```

`tools/test/run_host_tests.sh` checks the rows and the code. See [LICENSE.md](LICENSE.md).
