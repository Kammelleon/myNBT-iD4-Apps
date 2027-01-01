<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- for testers of the beta phone app: install, first setup, the car's own Wi-Fi -->

# Beta: the Apps Manager on your phone

> [!WARNING]
> **Beta, not car tested. Use at your own risk.** This exact build has never run in a car. It changes software in your
> head unit, which can stop working. Older versions of the two parts were each tried by their authors in one or two cars.
> Test with the car parked, ignition on, and a way to fix things (ENET cable and the Windows Manager).
> **Never run `/sbin/shutdown` on the head unit**: only disconnecting the car battery gets it back.

Built from the [beta-mobile](https://github.com/Kammelleon/myNBT-iD4-Apps/tree/beta-mobile) branch:
pull requests [101](https://github.com/Kammelleon/myNBT-iD4-Apps/pull/101) (phone app) and
[169](https://github.com/Kammelleon/myNBT-iD4-Apps/pull/169) (no cable, over the car's Wi-Fi). The car apps are the ones
of release 1.5.0, plus the new iDrive page **Car Wi-Fi** (under Vehicle information: the Wi-Fi's name, password and a QR code). That page works in a head unit emulator but this build of it has **never run in a car**.

## What you need

- The original NBT (see [compatibility](https://github.com/Kammelleon/myNBT-iD4-Apps#compatibility)).
- An ENET cable, or an ENET adapter with its own Wi-Fi, **for the first setup**.
- An Android phone (Android 8 or newer) or an iPhone (iOS 16 or newer).
- **Required** for use without a cable: **Android Auto and CarPlay** on the car, installed once from a Windows laptop
  with this beta's **Apps Manager** (the `.exe` below). It makes the car's Wi-Fi.
- For use without a cable: a **USB Wi-Fi stick in the car** (or a car that has the Wi-Fi antenna). Sticks listed by
  [nbt-aacp](https://github.com/valinet/nbt-aacp#wi-fi-adapters): TP-Link Archer T2U Nano, T2U v3, T2U Plus, T3U,
  T3U Nano, Mercusys MA30N, or a stick with an RTL8812BU chip. Check that list before you buy: similar names
  (T2U, T3U Plus) do not work.

## 1. Install the phone app

### Android

1. Download the `.apk` on the phone and open it.
2. Allow your browser to "install unknown apps" when Android asks. Play Protect may warn you: the app is not from the
   Play Store.

**Updating to a newer beta:** install the new `.apk` over the old one; your data stays. If Android refuses, you have to
uninstall first, which **deletes the SSH record** (see below): close SSH or save the record before that.

### iPhone

The `.ipa` is unsigned: you sign it yourself with your Apple ID, which can be a free one. Use a spare Apple ID if you
do not want to give your main one to a third-party tool.

**With [Sideloadly](https://sideloadly.io) (Windows or Mac):**

1. Install Sideloadly (on Windows it needs iTunes from Apple's website, not from the Microsoft Store).
2. Connect the iPhone by USB, drag the `.ipa` into Sideloadly, enter your Apple ID and press **Start**.
3. On the iPhone: **Settings > General > VPN & Device Management**, tap your Apple ID and **Trust** it.
4. **Settings > Privacy & Security > Developer Mode**: turn it on and restart the iPhone.

**With [AltStore](https://altstore.io):** install AltServer on the computer and AltStore on the iPhone as their guide
says, then in AltStore choose **My Apps > +** and pick the `.ipa`. Developer Mode as above.

**Free Apple ID:** the app stops opening after **7 days**. Sign it again with the same Apple ID (installing over it
keeps the app's data); AltStore can refresh it while your phone and AltServer are on the same network. A free account
can have 3 such apps at once.

## 2. First setup, with cable or adapter

1. Turn the ignition on and connect the phone to the car: the ENET adapter's Wi-Fi, or the ENET cable with a network
   adapter for the phone.
2. Open the app, accept the disclaimer, and allow **Local Network** access when the iPhone asks.
3. Press **Open SSH** if the head unit is locked. The app then offers **Save record**: **do it**. The record is what
   **Close SSH** needs to restore the original state, and it is deleted with the app. It holds your full VIN.
4. Press **Connect** or **Auto-connect**. The app asks whether this is your car: answer honestly.

## 3. Install the car apps from the phone

1. The apps of release 1.5.0 are inside the phone app. **Android Auto and CarPlay** is downloaded from GitHub: pick its
   version and press **Download for later** while you still have internet (an ENET adapter's Wi-Fi has none).
2. Connect, pick an app, press **Install**.
3. Press **Restart NBT** and wait. **Uninstall** removes an app the same way.

Keep the phone near and the ignition on while it works. **Download NBT logs** saves the logs for a report.

## 4. Without a cable: the car's own Wi-Fi

The head unit makes a Wi-Fi network for wireless CarPlay and Android Auto, using the USB stick. Your phone can join it
and reach the head unit there.

Once:

1. Plug the Wi-Fi stick into the car's USB port.
2. **Required:** on the laptop, run `myNBT-beta-….exe` from this release and, with the ENET cable, install
   **Android Auto and CarPlay** and **Car Wi-Fi**, then restart the NBT. Without the first the car makes no Wi-Fi.
   The `.exe` is not signed: if Windows warns, choose **More info > Run anyway**.
3. In iDrive open its **Settings > System > Developer Options** and tick **Enable web interface on port 8000** and
   **Enable SSH and SFTP on port 8000**.
4. Set up **wireless** Android Auto or CarPlay there.
5. On the car screen open **Vehicle information > Car Wi-Fi** and scan the QR code with your phone, or type in the
   name and password. (The phone app's **Show car Wi-Fi** button shows them too.)

Every time after that:

1. Ignition on. **Android: turn Bluetooth off**, port 8000 does not answer during wireless Android Auto.
2. Join the car's Wi-Fi in the phone's settings. Stay connected when the phone says it has no internet.
3. In the app choose **Manual**: address `192.168.105.1`, port `8000`, and the user and password of the **web interface**
   (`admin` unless you changed it), not the Wi-Fi password. Press **Connect**; it can take half a minute.

Anyone with the password can join the car's Wi-Fi. Do not share screenshots of it.

| It does not connect | Try |
|---|---|
| "This head unit has not made a Wi-Fi yet" | set up wireless Android Auto or CarPlay first |
| Joined, nothing answers | Bluetooth off on every Android phone in the car |
| Still nothing | open `http://192.168.105.1:8000/` in the phone's browser; a page means the address is right |

## What is not tested

- This build in any car, with any phone. Wi-Fi sticks with the phone app. iPhone over the car's Wi-Fi.
- The CI-built `.apk` and `.ipa` on a real phone, and installing the `.ipa` with Sideloadly or AltStore.

Report what you see, good or bad, in [Discussions](https://github.com/Kammelleon/myNBT-iD4-Apps/discussions) with your
car, NBT version, phone and the logs. Logs can contain your VIN.
