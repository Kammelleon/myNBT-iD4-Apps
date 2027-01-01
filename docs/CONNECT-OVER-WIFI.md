<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- how to reach the head unit over Wi-Fi from a computer or an Android phone, and where the QR code is -->

# Connect without a cable

The Apps Manager can reach the head unit in three ways. The last one needs no ENET cable or adapter at all.

| Way | Address | Port | Notes |
|---|---|---|---|
| ENET cable | found by itself | 22 | works before anything is set up |
| ENET adapter with its own Wi-Fi | depends on the adapter, for example `192.168.16.149` | 8000 | plugged into the OBD port, ignition on |
| **The car's own Wi-Fi** | `192.168.105.1` | 8000 | the network that Android Auto and CarPlay make for wireless use |

## Set up once

1. Install **[Android Auto and CarPlay](../README.md#android-auto-and-carplay)**, over the cable or from a USB stick.
2. In iDrive open its **Settings > System > Developer Options** and tick both **Enable web interface on port 8000** and
   **Enable SSH and SFTP on port 8000**.
3. For the car's own Wi-Fi, set up **wireless** Android Auto or CarPlay there. The head unit then makes its network.
4. Install **Car Wi-Fi** in the Manager and restart the NBT.

The login on port 8000 is the user and password of the web interface, `admin` unless you changed it. That is **not** the
Wi-Fi password.

## Where the QR code is

**In the car:** open **Vehicle information > Car Wi-Fi**. The code is on the right while the Wi-Fi is on. It is hidden in
split screen, where there is no room for it.

![Car Wi-Fi in iDrive, with a made-up network](images/car-wifi.png)

**In the Manager:** connect once in any way, then press **Show car Wi-Fi** on the left.

![Show car Wi-Fi in the Manager, with a made-up network](images/car-wifi-manager.png)

The network's name and password stay the same after a restart, so a phone or computer has to join only once.

## From an Android phone

This needs the [phone app](https://github.com/Kammelleon/myNBT-iD4-Apps/pull/101), which is still a pull request.

1. Switch the ignition on and **turn Bluetooth off on the phone**. During wireless Android Auto the head unit does not
   answer on port 8000.
2. Point the camera at the QR code and join the network. Stay connected when Android says that it has no internet.
3. Open the app and choose **Manual**: address `192.168.105.1`, port `8000`, and the user and password of the web interface.
4. Press **Connect**. Signing in can take half a minute.

With an ENET adapter, join the adapter's Wi-Fi instead and enter the address the head unit has there.

![The phone app's Manual form](images/car-wifi-phone.png)

## From a computer

1. Switch the ignition on. No phone may be using wireless Android Auto.
2. Join the car's Wi-Fi with the name and password from the page, or join the Wi-Fi of the ENET adapter.
3. Open the Manager, choose **Manual** and enter the address from the table, port `8000`, and the web interface's user and
   password.
4. Press **Connect**. Signing in can take half a minute over the car's Wi-Fi.

## If it does not connect

| What you see | What to do |
|---|---|
| The page says **Not set up** | set up wireless Android Auto or CarPlay first |
| The page says **Off** | the head unit's Wi-Fi is not running; switch the ignition on and wait a minute |
| The page says **On, port 8000 is off** | tick **Enable SSH and SFTP on port 8000** |
| Joined, but nothing answers | turn Bluetooth off on every Android phone in the car and try again |
| Still nothing | open `http://192.168.105.1:8000/` in a browser; when a page appears, the address and port are right |
| The password is refused | use the web interface's password, not the Wi-Fi's |

**Keep the code to yourself.** Whoever has it can join the car's Wi-Fi, so cover the password **and** the QR code before you
share a photo.
