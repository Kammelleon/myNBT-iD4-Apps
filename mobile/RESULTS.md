# Results on phones

What was seen on a real iPhone and a real Android phone, each in one car, and in the Android emulator and the iOS Simulator.

## iPhone 18 Pro Max in a BMW 535d (F10 LCI, 2015), 28 December 2026

iOS 27.3.1, NBT software `NBT_O16255A`, connected with an ENET cable.

| Step | Result |
|---|---|
| Open SSH | Works |
| Install the Android Auto and CarPlay package | Works, CarPlay runs afterwards over USB; wireless CarPlay was not tried |
| Install Boost and torque, Tuning Health, Trip and Fuel, Temperatures | Works |
| Restart NBT | Works |

Only these steps are confirmed in this car, with the app built from version 1.3.3 of the Manager.

## Pixel 9 Pro in a BMW 335i (F30), reported on 30 December 2026

Tested and reported by [Elektrik1](https://github.com/securiussec/myNBT-iD4-Apps/pull/1): Android 17, the original NBT,
connected over the car's own Wi-Fi without an ENET adapter.

| Step | Result |
|---|---|
| Connect | Works, after the app was built for Android 16; built for 37, Android 17 kept it away from the car |
| Update an app | Works |
| Restart NBT | Works |

Only these steps are confirmed in this car. The app was Elektrik1's own build, with release 1.4.2 and the changes of the
pull requests 129 and 169, which are not part of this branch's phone app. Bluetooth has to be off on the phone: during
wireless Android Auto the head unit does not answer on port 8000.

Everything below was done with the simulated car.

## Version 1.5.0, 31 December 2026

Not tried in a car yet. Both apps were built with everything from `main` up to this day.

| Step | Result |
|---|---|
| Android 16 emulator with the simulated car: Auto-connect to a locked unit, open SSH, detect the control units | Works |
| Install Boost and torque, restart, connect again | Works, the app is still installed |
| Check for updates | "Up to date" |
| Uninstall, restart, connect again | Works, the app is gone |
| Select apps: install Boost and torque and Temperatures at once | Works |
| Close SSH with the saved record | Works, the SSH port is refused afterwards |
| All 24 screens of `mobile/preview/pictures.py` in an iPhone simulator's browser, light and dark, 440 px wide | Fit |
| iPhone 18 Pro Max: install over the app of 1.4.0 and open it | Opens and shows v1.5.0; not connected to a car, real or simulated |

This run showed two mistakes, both corrected and checked again in the emulator: the bar of Select apps was half below the
screen, and with a dark page on a phone set to light the signs of Android's status bar were white on white. The iPhone
was tried before these two corrections.

### Tablets, 31 December 2026

The whole app, Node included, with the simulated car. No real tablet was used.

| Step | Result |
|---|---|
| Android 16 emulator, Pixel Tablet: connect, open SSH, install Boost and torque, select two apps; 8 screens, upright and on its side, light and dark | Works, everything fits |
| iOS Simulator, iPad Pro 11-inch: connect, open SSH, install and uninstall Boost and torque, select two apps, restart; 25 screens, upright and on its side, light and dark | Works, everything fits |
| iOS Simulator, iPhone 18 Pro Max: the same 25 screens, light | Works, everything fits |

For the iOS Simulator a copy of the built app was changed: a script pressed its controls, and its connections went to
the simulated car on the same Mac. The search for the car was therefore not tested there.

The first run showed a stretched phone layout on tablets, so they got their own. It also showed that Android's status bar
turned white on white again when a device with a dark page was rotated, and that on an iPad the pictures of the apps
scrolled behind the clock and the battery. Both are corrected and were checked again.

Not tried with 1.5.0: Update all, uninstalling several apps at once, downloading logs, the phone package.

## Version 1.4.0, 28 December 2026

Not tried in a car yet.

| Step | Result |
|---|---|
| iPhone 18 Pro Max: install over the app of 1.3.3 | Installed |
| Android emulator with the simulated car: connect, open SSH, install Boost and torque | Works, 7 of 7 files |
| All screens of `mobile/preview/pictures.py`, light and dark, 440 px wide | Fit |

Not tried with 1.4.0: the new options "Apps while driving" and "Reopen last page", other languages than English, and the
new apps.

## iPhone 18 Pro Max with the simulated car, 28 December 2026

The app was installed from Xcode's build, with Lockdown Mode on. The simulated car ran on a Mac in the same Wi-Fi.

| Step | Result |
|---|---|
| Start, list of apps, disclaimer | Works |
| List of versions from GitHub | Works |
| First Auto-connect | The app explains the question of iOS with an example, then iOS asks |
| Allow | Connects without a second tap |
| Don't Allow | The steps to turn access on; connects by itself once Local Network is on |
| Local Network turned off while connected | "Connection lost"; the next Auto-connect shows the same steps |
| "Is this your car?" answered with No | Nothing was sent to the simulated car |
| Answered with Yes | The install goes on, 7 of 7 files; the first file took about a minute while the Mac was busy |
| Auto-connect after that | Gateway found, signed in over SSH, control units read |
| Install Boost and torque, style Classic | Works, 7 of 7 files |
| Restart NBT through the gateway | Works, the app is still installed afterwards |
| The phone locked for 15 seconds during an install | The install goes on, 7 of 7 files |
| The phone locked for 2 minutes during an install | "Interrupted" and "Connection lost", no success is shown |
| Auto-connect after that | The app is shown as Incomplete, with Reinstall and Uninstall |
| Reinstall while the lock of the cut install is left | Refused, with how to restart the head unit by hand |
| Reinstall after the lock is gone | Works, 7 of 7 files, no half-written file is left |
| Save the SSH record | The share sheet shows it as one file, saved to Files |
| Delete the app, install it, Save record | "No SSH record is saved on this phone." |
| Add the saved record | Added, the message names the end of the VIN |
| Open logs folder | The share sheet shows the log of this start as one file |
| Uninstall, restart, connect again | Works, the removal is finished |
| Download the Android Auto and CarPlay package | Works, the checksum matches GitHub's |

The car question came before the first change in this run. Now it comes when the app connects, as the later run shows:

| Step of the later run | Result |
|---|---|
| First Auto-connect | "No head unit found", the second one found it. A packet was lost; the app now searches twice |
| "Is this your car?" at the connection | Shown before any command reached the head unit |
| Install Boost and torque | Works, 7 of 7 files |
| Install the Android Auto and CarPlay package into slot A | Works, 44 of 44 files |
| Download NBT logs with both installed | The share sheet shows three files; the two log files of the page were made up |
| Install with the red bar and slow copies, in the next version | The bar is red until the end, 7 of 7 files. The known car is not asked about again |

The SSH record was made up for the simulated car and put into the app from the Mac.

For the locked phone the simulated car took six seconds for each file, and its lock was removed by hand in place of a
restart.

Not tried in this run:

- The help for an adapter without an address: with the USB cable to the Mac the iPhone has a `169.254` address.
- Close SSH, and Open SSH with the simulated car. The firewall of the Mac gives no answer for a closed port, so the app says "SSH state unclear".
- A search of the whole 169.254 range, as with an ENET cable.
- The second slot of the phone package, updating an app.
- Restarting the head unit by hand with the volume knob. How long to hold it comes from public guides, 15 to 60 seconds.

## Android emulator with the simulated car, 28 December 2026

Android 16 in the emulator on the same Mac.

| Step | Result |
|---|---|
| First start, disclaimer, list of apps, versions from GitHub | Works |
| Network adapters | Wi-Fi and Ethernet are listed with their addresses |
| Auto-connect to a locked unit | "Unit locked", Open SSH is offered |
| Open SSH | Asks whether this is your car, opens it, offers to save the record, connects |
| Install Boost and torque | Works; the notification is there during the install and gone afterwards |
| Restart NBT, connect again | Works, the app is still installed |
| Uninstall, restart, connect again | Works, the removal is finished |
| Download the Android Auto and CarPlay package | Works, the checksum matches GitHub's |
| Open logs folder | The share sheet shows the log as one file |
| Close SSH with the saved record | Works, port 22 is refused afterwards |
| Close SSH without a record | Two questions of the phone, the first with the full VIN; port 22 is refused afterwards |
| The same, with a record added while the question is open | Refused, the app asks for Check SSH first |
| The phone locked for 50 seconds during an install, with Android's idle mode forced | The install is finished while locked; the connection is lost afterwards |
| Delete the app, install it, Save record | "No SSH record is saved on this phone." |
| Add a saved record from Downloads | Added, the message names the end of the VIN |
| Install the Android Auto and CarPlay package | Works, into slot A |
| Download NBT logs with both installed | The share sheet shows the zip and two log files |
| Download NBT logs with nothing installed | "No logs: none of the apps is installed." |
| Back key | Closes a dialog, goes from an app to the list, then leaves the app; the connection stays |
| "Is this your car?" at the connection, answered with No | Disconnected, no command reached the head unit |
| Wi-Fi and cable connected at once, first one chosen, then the other | Connects through the chosen one each time |
| The notification switched on and off 40 times quickly | No crash |
| Dark mode | Follows the phone |
| Full VIN in the app's logs or in Android's log | Not found |

One Close SSH ended with "SSH may still be open": the helper that stands in for port 22 closed it up to 0.3 seconds
late. It looks every 0.01 seconds now.

The two log files of the head unit were made up, because the apps do not run in the simulated car.

Not tried in the emulator: a Wi-Fi network without internet, a USB network adapter, the second slot of the phone package,
updating an app, saving a record through the share sheet.
