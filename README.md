<div align="center">

<img src="manager/assets/icon.png" alt="" width="96">

# myNBT – iDrive 4 Apps

**Apps for the original NBT head unit (iDrive 4): CarPlay, Android Auto, custom gauges, live data and more.**

[![Release](https://img.shields.io/github/v/release/Kammelleon/myNBT-iD4-Apps?label=release)](https://github.com/Kammelleon/myNBT-iD4-Apps/releases/tag/v1.5.0)
[![Downloads](https://img.shields.io/github/downloads/Kammelleon/myNBT-iD4-Apps/total?label=downloads&color=2ea44f)](../../releases)
[![Licence](https://img.shields.io/badge/licence-GPL--3.0%20%7C%20PolyForm%20NC-blue)](LICENSE.md)
[![Head unit](https://img.shields.io/badge/head%20unit-NBT%20(iDrive%204)-1c69d4)](#requirements)
[![Apps Manager](https://img.shields.io/badge/Apps%20Manager-Windows-0078d4)](manager/README.md)

<table>
  <tr>
    <td align="center">
      <h3>☕ Support myNBT with a donation</h3>
      <b>Do you enjoy these apps in your car? You can donate the price of a coffee to help the project along.</b>
      <br><br>
      <a href="https://buycoffee.to/kammelleon"><img src="https://img.shields.io/badge/Donate-Buy%20me%20a%20coffee-00a962?style=for-the-badge&logo=buymeacoffee&logoColor=white" alt="Donate: buy me a coffee" height="36"></a>
      <br><br>
      Donations are <b>100% voluntary</b>. Every app stays free, and a donation unlocks nothing extra.
    </td>
  </tr>
</table>

</div>

**myNBT – iDrive 4 Apps** is a collection of the best apps for the **original NBT** head unit (F-series iDrive 4,
2013–2016, QNX 6.5 on x86) in one installer. The [myNBT Apps Manager](manager/README.md#mynbt-apps-manager) works like
an app store for your NBT: pick an app, then install, update or remove it in a few clicks. Apps can add, for example,
**Apple CarPlay** and **Android Auto**, **custom gauges** and **live data** from the car. Everything runs on the head
unit itself.

**Not** for NBT Evo, CIC, EntryNav or later iDrive generations.

> **Important:** an unofficial, experimental hobby project. Installing it modifies your head unit and can leave it
> unusable. You do so **at your own risk**; to the extent permitted by law, the authors accept no liability. Read the
> [disclaimer](#disclaimer-and-limitation-of-liability) before you install anything.

<div align="center">

<table>
  <tr>
    <td align="center"><img src="docs/images/performance-boost.png" alt="Performance Dashboard" width="420"><br><b>Performance Dashboard</b></td>
    <td align="center"><img src="docs/images/acceleration-timer.png" alt="Acceleration" width="420"><br><b>Acceleration</b></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/xdrive.png" alt="xDrive Control" width="420"><br><b>xDrive Control</b></td>
    <td align="center"><img src="docs/images/fault-codes.png" alt="Fault Memory" width="420"><br><b>Fault Memory</b></td>
  </tr>
  <tr>
    <td align="center" colspan="2"><img src="docs/images/particulate-filter-bars.png" alt="Particulate Filter" width="420"><br><b>Particulate Filter</b></td>
  </tr>
</table>

</div>

## myNBT Apps Manager

The [myNBT Apps Manager](manager/README.md) is an app store for your NBT: a Windows app that shows the best apps for
the head unit and installs them over the ENET cable in a few clicks.

- Finds the head unit on the ENET network and connects over SSH as root.
- **Opens SSH itself** over the ENET cable (UDS Seed/Key), so no separate unlock tool or feature code is needed. It
  saves the unit's original state first and can close SSH again afterwards. The unlock method is the work of **mmsa-tech**
  ([nbt-tool](https://github.com/mmsa-tech/nbt-tool)); the Apps Manager only reimplements it ([Credits](#credits)).
- Shows which apps are installed, and installs, updates or removes each one.
- **Check for updates** compares the files on the head unit with the ones in the Manager. The Manager also does this
  by itself after it connects, and **Update all** then updates one app after the other.
  A newer Manager comes first: app updates show once it runs.
- **Select apps** installs or uninstalls several apps in one go, one after the other.
- Finds new versions of **Android Auto and CarPlay** on their project's GitHub page, and downloads and installs the one
  you pick.
- **Restart NBT** sends the same diagnostic reset as iDrive's own Reboot, never a shutdown.
- **Apps while driving** (**Additional options**, off by default) is for cars from Australia, Hong Kong and
  Taiwan, where iDrive greys out added apps unless the car is parked. It works after a restart of the head unit, for the
  dashboards installed or updated with this version; newer versions of Android Auto and CarPlay do the same by themselves.
  Nobody has tried it with our dashboards in such a car yet. Follow the law where you drive.
- **Reopen last page** (**Additional options**, off by default) opens the dashboard you had on the screen again when
  iDrive starts and after the rear camera. A page you left yourself stays closed. It works after a restart of the head
  unit, for the dashboards installed or updated with this version. Nobody has tried it in a car yet.

<p align="center">
  <img src="docs/images/apps-manager.png" alt="The myNBT Apps Manager" width="820">
</p>

## Contents

- [Apps](#apps)
- [Requirements](#requirements)
- [Install](#install)
- [Android Auto and CarPlay](#android-auto-and-carplay)
- [Testers welcome](#testers-welcome)
- [Reporting problems](#reporting-problems)
- [Contributors](#contributors) · [Credits](#credits) · [License](#license) · [Disclaimer](#disclaimer-and-limitation-of-liability)

## Apps

The dashboards come in several styles, picked with a live preview when you install them: **Basic**, **M Gauges**,
**M Bars** and **Classic**, which looks factory-fitted. Every style shows metric or imperial units.
To change the style, install the app again with another one.

The apps speak **English, Polish, German, French, Spanish, Italian, Portuguese, Czech, Turkish, Russian, Ukrainian, Chinese and
Japanese**. Pick the language of an app when you install it. Fault descriptions stay English.
[Correct a word or add a language](platform/languages/README.md).

| | |
|---|---|
| <img src="docs/images/android-auto-and-carplay.png" alt="Android Auto and CarPlay" width="420"> | **[Android Auto and CarPlay](#android-auto-and-carplay)**<br>Android Auto from an Android phone or CarPlay from an iPhone, on the USB cable or wirelessly through a bridge board. Full screen, with the iDrive controller, steering wheel, car microphone and sound. |
| <img src="docs/images/performance-boost.png" alt="Performance Dashboard" width="420"> | **[Performance Dashboard](apps/boost-sport/README.md)**<br>An instruments page in **Vehicle information**: engine speed, road speed, signed torque, coolant and oil temperatures. Reads them from iDrive's car data (CDS): `engine.RPMSpeed`, `driving.speedActual`, `engine.torque` and `engine.temperature`. The oil comes from the engine's own sensor where the detected control unit has one. |
| <img src="docs/images/acceleration-timer.png" alt="Acceleration Timer" width="420"> | **[Acceleration Timer](apps/acceleration-timer/README.md)**<br>Its own **Vehicle information** entry that times 0–100, 100–200 and 80–120 km/h, with the last and best results. Times them from the road speed in iDrive's car data (CDS `driving.speedActual`). |
| <img src="docs/images/trip-and-fuel.png" alt="Trip and Fuel" width="420"> | **[Trip and Fuel](apps/trip-and-fuel/README.md)**<br>Live fuel consumption, range, tank level, trip averages and distance, outside and cabin temperatures and battery charge from CDS. |
| <img src="docs/images/trip-cost.png" alt="Trip Cost" width="420"> | **[Trip Cost](apps/trip-cost/README.md)**<br>**Vehicle information > Trip Cost** shows what the fuel of the trip costs in euros: the total, per 100 km now and on average, per hour and to fill the tank. The price of a litre is set on the page with + and −. Not confirmed in a car yet. |
| <img src="docs/images/g-force.png" alt="G-Force" width="420"> | **[G-Force](apps/g-force/README.md)**<br>A four-arm g-meter with directional peaks, throttle, steering and brake contact from iDrive CDS. |
| <img src="docs/images/engine-temperatures.png" alt="Temperatures" width="420"> | **[Temperatures](apps/engine-temperatures/README.md)**<br>Coolant from iDrive, plus engine oil from the engine's own sensor, gearbox oil and charge air read from the detected engine and gearbox control units. Cars with a manual gearbox get a version without gearbox oil. |
| <img src="docs/images/tuning-health.png" alt="Tuning Health" width="420"> | **[Tuning Health](apps/tuning-health/README.md)**<br>**Vehicle information > Health** compares boost, rail pressure and lambda with their targets and shows charge air, oil and coolant temperatures. The DIDs come from the detected engine control unit. |
| <img src="docs/images/particulate-filter-bars.png" alt="Particulate filter" width="420"> | **[Particulate Filter](apps/particulate-filter/README.md)**<br>**Vehicle information > Particulate filter**, for diesel engines: when the filter regenerates and for how long, soot, exhaust temperature and pressure drop, and the distance between regenerations. Read from the detected engine control unit. |
| <img src="docs/images/battery-bars.png" alt="Battery" width="420"> | **[Battery](apps/battery/README.md)**<br>**Vehicle information > Battery**, for petrol and diesel engines: charge, whether the battery is being charged or supplies the car, voltage, current, temperature, what the alternator gives and the drain while parked. Not confirmed in a car yet. |
| <img src="docs/images/oil-pressure.png" alt="Oil pressure" width="420"> | **[Oil pressure](apps/oil-pressure/README.md)**<br>**Vehicle information > Oil pressure** shows the engine oil pressure with its lowest and highest value, for engines with a pressure sensor: N55, S55, N20 and N13. Not confirmed in a car yet. |
| <img src="docs/images/cylinder-balance.png" alt="Cylinder balance" width="420"> | **[Cylinder balance](apps/cylinder-balance/README.md)**<br>**Vehicle information > Cylinder balance** compares the cylinders at idle: the fuel correction of a diesel or the rough running of a petrol engine. Not confirmed in a car yet. |
| <img src="docs/images/fault-codes.png" alt="Fault memory" width="420"> | **[Fault memory](apps/fault-codes/README.md)**<br>**Vehicle information > Fault memory** reads the stored faults of every control unit of the car and shows on the car where they are, with descriptions for the most common ones. Faults can be cleared one unit at a time, except in safety systems such as the airbag and the steering. No diagnostic laptop needed. |
| <img src="docs/images/xdrive.png" alt="xDrive status" width="420"> | **[xDrive](apps/xdrive/README.md)**<br>**Vehicle information > xDrive** switches xDrive on and off while the car stands in P, or with the parking brake set in a manual car, and lights the driven axles on the head unit's own car render. |
| <img src="docs/images/mhd.png" alt="MHD" width="420"> | **[MHD](apps/mhd/README.md)**<br>**Vehicle information > MHD**, for N55 and S55 engines flashed with MHD: map 1 to 4, exhaust flap and maximum cooling. Not confirmed in a car yet. |
| <img src="docs/images/my-dash.png" alt="My BMW" width="420"> | **[My BMW](apps/my-dash/README.md)**<br>**Vehicle information > My BMW**, shows boost, rail pressure, lambda, temperatures, fuel and battery on one page, with oil pressure on petrol engines and filter soot on diesels. Optional buttons work only with tuning tools flashed to the car: map 1 to 4, exhaust flap and maximum cooling (petrol only) need **MHD+**, the AWD mode needs **xDelete Live**. |
| <img src="docs/images/boost-and-torque.png" alt="Boost and torque" width="420"> | **[Boost and torque](apps/boost-and-torque/README.md)**<br>Boost and torque dials. Boost comes straight from the engine control unit by DID; the Manager fills in the DIDs and scales of the detected control unit, or you enter them before installing. |

### In the car

<p align="center">
  <img src="docs/images/performance-dashboard-drive.webp" alt="The Performance Dashboard on the NBT screen while the car accelerates" width="640">
  <br><em>The Performance Dashboard on the NBT while accelerating.</em>
</p>

## Requirements

- **A car with the original NBT.** CIC, NBT Evo and EntryNav are not supported.
- **REMOTE_HMI turned on in the HU_NBT coding.** The apps run as pages inside iDrive's remote HMI, so without it iDrive
  does not load them and nothing shows up. Many units have it on already. You can code it with E-Sys or any other coding
  tool. Leave TERMINAL_UI as it is: the apps work without it, and on several cars coding it failed and left a black
  screen.
- **A laptop** for the myNBT Apps Manager: Windows, or [macOS or Linux](manager/README.md#macos-and-linux).
- **An ENET cable** from the laptop to the OBD port, with the ignition on. The NBT is usually at `169.254.199.99`,
  but sometimes it picks another `169.254.x.x` address. The Manager's search finds it on any of the laptop's network
  adapters.
- **SSH root access to the NBT.** The stock unit keeps SSH closed, but the Apps Manager opens it itself over the ENET
  cable (UDS Seed/Key) and can close it again — no feature code or separate unlock tool (such as FeatureInstaller)
  needed. It saves the unit's original state first and only opens one still in the stock locked state. A unit already
  unlocked another way works too.
- **Whatever an app needs on its own**, such as a phone cable or a supported engine: see the app's section or README.

## Install

> [!WARNING]
> Experimental software that modifies the vehicle's head unit. Installation or use may cause an inoperable head unit,
> unexpected restarts, or loss of camera, parking-assistance and other functionality. Read the
> [disclaimer](#disclaimer-and-limitation-of-liability) before
> proceeding. The installer asks you to confirm this before it starts.

1. **Download the myNBT Apps Manager** (`myNBT-Apps-Manager-<version>.exe`) from [Releases](../../releases) and run
   it. It is a portable app, so there is nothing to install on the laptop. Later versions come
   [from the Manager itself](manager/README.md#updates-of-the-manager).
2. **Connect the laptop** with the ENET cable and turn the ignition on.
3. **Connect to the head unit.** **Auto-connect** finds it and signs in by itself; if the unit is still
   locked, **Open SSH** opens it over the ENET cable first. **Manual** takes the address, the login and the SSH
   password by hand. [How the SSH check works](manager/README.md#checking-ssh-access).
4. **Pick an app** and click **Install**. **Check for updates** compares the copy on the head unit with the one in
   the Manager and offers **Update** when they differ; **Uninstall** removes the app.
5. **Restart the head unit** with **Restart NBT** under Disconnect. After the restart the app shows up in iDrive,
   where its README says. A message counts down **two minutes**: an app whose head unit goes off sooner after its first
   start stays off until you install it again. **OK** hides the message, the check goes on. **Restart NBT** does not count as that. Several apps can share one restart.

## Android Auto and CarPlay

**Android Auto** and **Apple CarPlay** in one app, by Valentin Radu:
[valinet/nbt-aacp](https://github.com/valinet/nbt-aacp), where its full documentation is. Plug in an Android phone and
Android Auto starts; plug in an iPhone and CarPlay starts.

This repository holds no copy of it. The Apps Manager lists that project's releases, says when a newer one is out and
installs the one you pick ([how it works](apps/android-auto-and-carplay/README.md)). The laptop needs the internet for
that. **Download for later** at home, and you can install it in the car without.

**Opening it:** the first time a phone connects after the car starts, the picture opens by itself. After that:

- **hold BACK** on any iDrive screen, or
- in **Multimedia**, pick the phone as the audio source (its row is there on cars with Online Entertainment coded).

**What you need:** a good quality USB cable that carries data, plugged into the NBT's own USB port. Without a cable:
from version 2026.12.24 on, one of the Wi-Fi sticks [that project lists](https://github.com/valinet/nbt-aacp#wi-fi-adapters)
or, in a car with the Wi-Fi antenna, the NBT's own Wi-Fi. A bridge board such as a
[Raspberry Pi 3 A+](apps/android-auto-and-carplay/tools/wireless-bridge/README.md) works too.

## Testers welcome

Reports from other cars, engines, NBT software levels and phones are very welcome, whether it works or not: post a
[compatibility report](../../discussions/new?category=compatibility-reports) or write to **kamilbugla22@icloud.com**.

## Reporting problems

Connect to the head unit in the Apps Manager and press **Download NBT logs**. A folder opens with the logs of every
installed app, also from before the last restarts. Attach it to a
[bug report](../../discussions/new?category=bug-reports) in Discussions; the form asks for the car, the NBT version and
the app. A problem in Android Auto or CarPlay itself is best reported in
[its own project](https://github.com/valinet/nbt-aacp/discussions), with those logs. How a release works on your car as a whole goes to
[Compatibility Reports](../../discussions/new?category=compatibility-reports).
If the Apps Manager itself failed, attach its own log too: every start writes one to `mynbt/logs/installer` next to the
program. The logs can contain the car's VIN and the phone's name: remove them if you do not want them public.

## Contributors

- [Kammelleon](https://github.com/Kammelleon): author
- [Ryan88x](https://github.com/Ryan88x): Temperatures for manual gearboxes, the engine's own oil sensor, Auto-connect sign-in,
  Classic fixes

## Credits

- [valinet/nbt-aacp](https://github.com/valinet/nbt-aacp) by **Valentin Radu (valinet)**: Android Auto and CarPlay, as
  the Apps Manager installs them.
- [JayJay3071/nbt-android-auto](https://github.com/JayJay3071/nbt-android-auto) by **JayJay3071**: the project both
  started from, and the installer whose head unit part the Apps Manager ports.
- **NBT-AAD** by nanaisu ([Sq00ky/Supra-iDrive6-Android-Auto](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)):
  the MOST client that reads the engine control unit.
- **nbt-tool** by **mmsa-tech** ([mmsa-tech/nbt-tool](https://github.com/mmsa-tech/nbt-tool)): the author of the SSH
  unlock over ENET — the HSFZ transport, the UDS sequence and the NBT security-access key. The Apps Manager's SSH
  opener is an independent reimplementation of that work; the method and the keys are theirs, not ours.
- **ghreyy59** ([valinet/nbt-aacp](https://github.com/valinet/nbt-aacp)) and **Metsavend**: the way to keep added apps usable
  while driving, by answering the question iDrive asks about each app. The code here is our own.

## License

The repository has parts under different licences: overview in [LICENSE.md](LICENSE.md), file by file in
[NOTICE.md](NOTICE.md).

- **Kamil Bugla's (Kammelleon) parts**: the myNBT Apps Manager, the apps Performance Dashboard, Acceleration Timer, Trip
  and Fuel, G-Force, Temperatures, Tuning Health, Battery, Oil pressure, Cylinder balance, xDrive, MHD and Boost and torque,
  and the code they share. [GNU GPL version 3](LICENSE-GPL-3.0.txt) with an author attribution term
  (section 7(b)): every copy of these files, or of a work based on them, must keep the Required Notice below in its
  documentation and in the legal notices it shows.
- **The bridge board for wireless CarPlay** by Valentin Radu and JayJay3071: GNU GPL version 3.
- **The MOST client from NBT-AAD**, which two of the apps' readers are built with: [PolyForm Noncommercial License
  1.0.0](LICENSE-PolyForm-Noncommercial-1.0.0.md), free for private and other noncommercial use, **no commercial use**.
- **The SSH unlock over ENET** is the work of **mmsa-tech** ([nbt-tool](https://github.com/mmsa-tech/nbt-tool), GNU GPL
  version 3); the Apps Manager reimplements it and uses its NBT key pair and UDS constants.
- **Android Auto and CarPlay** are downloaded from their own project, under its licences, for noncommercial use.

Required Notice: Based on myNBT-iD4-Apps by Kamil Bugla (Kammelleon), https://github.com/Kammelleon

Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)

Required Notice: Copyright (c) 2026 mmsa-tech, nbt-tool contributors (https://github.com/mmsa-tech/nbt-tool)

## Disclaimer and limitation of liability

### ⛔ Not for sale

**You are prohibited from selling or reselling myNBT – iDrive 4 Apps.** You are also prohibited from charging anyone to
install it, set it up or update it.

The program is free. Download it from [Releases](../../releases). If someone asks you to pay for it, do not pay.

The releases contain parts under the [PolyForm Noncommercial License](LICENSE-PolyForm-Noncommercial-1.0.0.md).
Commercial use of them is not allowed.

**Unofficial, experimental project.** myNBT – iDrive 4 Apps is an independent, non-commercial hobby project. It is not affiliated
with, authorised by, sponsored by or endorsed by BMW AG, Harman, Apple Inc. or Google LLC. BMW, iDrive, CarPlay and
Android Auto are trademarks of their respective owners. References to these names identify the systems with which the
project is intended to interact and do not imply official approval.

For the purposes of this notice, "Software" includes the project's source code, binaries, installers, scripts,
configuration files and accompanying documentation.

**No warranty.** To the maximum extent permitted by applicable law, the Software is provided "AS IS" and "AS AVAILABLE",
without warranties or conditions of any kind, whether express, implied or statutory, including merchantability, fitness
for a particular purpose and non-infringement. No assurance is given that the Software is error-free, secure, reliable
or compatible with any particular vehicle, head unit, firmware version, phone or other equipment, or that it will remain
compatible after updates.

**Installation and use at your own risk.** Obtaining root access and installing, updating, configuring or removing the
Software may modify the head unit beyond its original configuration. These modifications may cause instability, crashes,
loss of functionality, data loss, security vulnerabilities or permanent damage, including an inoperable ("bricked") head
unit. They may also interfere with other vehicle functions, including the reversing camera, park distance control,
displays and audible alerts.

Diagnosis, recovery, reprogramming, repair or replacement may require specialist assistance and involve substantial
costs. Modifications may also affect manufacturer warranty coverage or eligibility for manufacturer-supported service,
subject to applicable law and the relevant warranty terms.

You are responsible for deciding whether to install and use the Software and for taking appropriate precautions for your
particular setup, including backups where available. Installation and use are at your own risk to the extent permitted
by applicable law.

**Limitation of liability.** Subject to the mandatory legal protections below and to the maximum extent permitted by
applicable law, the authors, maintainers, contributors and copyright holders of this project and its upstream components
shall not be liable to you for any claim, damage, loss or expense arising out of or relating to the Software, its
installation, updating, configuration, removal, use or inability to be used, or reliance on its documentation.

This limitation includes direct, indirect, incidental, special and consequential losses; damage to a vehicle, head unit,
phone or other property; diagnosis, recovery, repair, replacement, reprogramming and towing costs; loss of use; and loss
or corruption of data. It applies regardless of the legal basis of the claim, including contract, tort (including
negligence) or otherwise, even if the possibility of such damage has been advised.

**Safety guidance.** Perform installation, updates, configuration and initial testing only while the vehicle is safely
parked. Camera images, displays and parking alerts may be unavailable, delayed or incorrect. Never rely solely on them:
check your surroundings directly and use appropriate precautions when manoeuvring. Do not operate your phone or
configure the Software while driving. If a modification affects safe vehicle operation, have the problem addressed
before driving.

**Legal compliance and third-party terms.** You are responsible for ensuring that your installation and use comply with
applicable laws and any third-party terms that apply to you. This notice does not grant permission to use third-party
proprietary software, services or trademarks beyond the rights otherwise available to you.

**No commitment to support.** Unless required by applicable law or expressly agreed in writing, no author, maintainer or
contributor undertakes to provide support, maintenance, security fixes, bug fixes, updates or continued compatibility.

**Mandatory legal protections.** Nothing in this notice excludes or limits liability for fraud or intentional
misconduct, or any other liability that cannot lawfully be excluded or limited. This includes liability for gross
negligence or death or personal injury where applicable law prohibits its exclusion or limitation. Nothing in this
notice waives any non-waivable statutory rights.

**Applicable licences.** The Software and its components remain subject to their respective licences and third-party
notices. This notice supplements those licences; it does not replace them or impose additional restrictions on the
rights they grant. If there is a conflict, the applicable licence governs the relevant component.
