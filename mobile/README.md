# The Apps Manager on a phone

The iPhone and Android app runs the Manager's own code and page. The build copies them from `manager/` and `apps/`;
this folder holds only what a phone needs in addition.

**Only tried on two cars so far**: a BMW 535d (F10 LCI) from 2015 with an iPhone, and a BMW 335i (F30) with an Android phone.
It needs more testing before you use it on another car. [RESULTS.md](RESULTS.md) lists what was tried.

| Folder | Content |
|---|---|
| `build/` | Copies the Manager's files, its page and the head unit files into `mobile/dist` |
| `node/` | Starts the Manager's code inside the phone app, finds the gateway, downloads from GitHub and asks which car it is |
| `www/` | The page's connection to Node, its layout for a phone and the phone's own dialogs |
| `native/` | The Xcode and Android projects and their packages; `PhoneHost` is what the code asks the phone for |
| `preview/` | The phone app in a browser, connected to the [simulated car](../manager/tools/sim-car) |

What the phone app does in addition to the Manager:

- Nothing uses the network before the disclaimer is accepted.
- It explains the local network permission before iOS asks for it, and shows the steps when access is off.
- When it connects, and before it opens or closes SSH, it asks whether this is your car, unless it is the one used last.
  A phone can join the Wi-Fi adapter of another car by itself. After a No it disconnects. It saves a SHA-256 of the VIN and its last seven characters, not the VIN.
- When the phone locks during a change, it asks the phone for time to finish. A lost connection is shown as interrupted,
  a restart is never sent from the background, and after the return the connection is checked first.
- The record of the original SSH state can be saved outside the app and added again, because deleting the app deletes
  it. The file holds the full VIN. A copy never takes a saved record back to an earlier phase, and all files of the app
  stay out of the phone's backups.
- When no car answers in a small network, it searches once more, because Wi-Fi easily loses a packet. The search of the
  whole ENET range takes about half a minute and says so.
- On a tablet the apps stand side by side, and with the tablet on its side the head unit stays in view on the left. A
  phone keeps its own layout, also on its side.
- Logs and records go to the share sheet as files, not as a folder. Capacitor's own log is off: it would show a typed password.

## In a browser

Docker is required. No car is connected.

```sh
tools/dev/node.sh sh mobile/build/payload.sh
PREVIEW=1 tools/dev/node.sh node mobile/preview/server.js --listen 0.0.0.0
```

The first command takes the head unit files from the official release and compares them with its checksums. Then open
<http://localhost:8080>. `--fresh` forgets the accepted disclaimer and the saved records, `--open` starts with SSH open.

`mobile/preview/pictures.py <simulator id> <folder> <width>` goes through the screens in an iPhone or iPad simulator, checks that
nothing sticks out and saves a picture of each one.

## On an iPhone

Node runs in a container, Xcode on the Mac. Once, and after every change of packages:

```sh
tools/dev/node.sh npm ci --ignore-scripts
tools/dev/node.sh sh -c 'cd mobile/native && npm ci --ignore-scripts'
tools/dev/fetch-ios-node.sh
tools/dev/node.sh sh mobile/build/payload.sh
```

After every change of code:

```sh
tools/dev/node.sh node mobile/build/index.js
tools/dev/node.sh sh -c 'cd mobile/native && npx cap sync ios'
```

Then open `mobile/native/ios/App/App.xcodeproj` in Xcode and choose your own team under Signing. The team stays out of
commits.

The whole app, Node included, also runs in the iOS Simulator of a Mac with Apple silicon. An app in the simulator is a
process on the Mac, not a phone in a virtual machine: Node then runs outside the container, with the Mac's network and
without the limits of a phone. So it shows the screens and the steps, but a real iPhone or iPad has the last word on the
local network permission, on locking the screen and on speed. To look at the native app without Node, set `startMode` to
`manual` in `ios/App/App/capacitor.config.json`, a copy that the next sync writes again; the page then stays empty.
The search leaves out the phone's own address, which in the simulator is the Mac's, so it does not find a simulated car on
the same Mac.

The simulated car for a real iPhone in the same Wi-Fi, with SSH closed at first:

```sh
SIM_CAR=locked tools/dev/node.sh node manager/tools/sim-car/index.js --host 0.0.0.0 --locked \
  --hu-ip <address of the Mac> --built-in-password --payload build/payload
/usr/bin/python3 tools/dev/sim_car_port.py <address of the iPhone>
```

The second command opens port 22 of the Mac to that iPhone only while the simulated car has SSH open. Remote Login of
the Mac has to be off, because it uses the same port.

With the firewall of the Mac in stealth mode a closed port gives no answer, so the app says "SSH state unclear" and does
not offer Open SSH. Leave out `--locked` to test everything else.
`--fault slow=6` makes every file take six seconds, long enough to lock the phone in the middle of an install.

## On Android

Tested in the Android emulator and, for a few steps, on a Pixel 9 Pro in a car ([RESULTS.md](RESULTS.md)). Required in Android Studio's SDK:
platform 37, NDK 28.2.13676358, CMake 3.22.1 and, for the emulator, an Android 16 image with Google APIs. Gradle takes Node for Android
from its release on GitHub and compares it with a fixed SHA-256.

After the same first commands as for the iPhone, without `fetch-ios-node.sh`:

```sh
tools/dev/node.sh node mobile/build/index.js
tools/dev/node.sh sh -c 'cd mobile/native && npx cap sync android'
cd mobile/native/android && ./gradlew assembleDebug
```

`JAVA_HOME` and `ANDROID_HOME` have to be set for the last command. The app is in `app/build/outputs/apk/debug/`.

The simulated car for the emulator, open to this computer only:

```sh
SIM_CAR=here tools/dev/node.sh node manager/tools/sim-car/index.js --host 0.0.0.0 --locked \
  --hu-ip 10.0.2.2 --built-in-password --payload build/payload
/usr/bin/python3 tools/dev/sim_car_port.py 127.0.0.1 2322
adb root
adb shell iptables -t nat -A OUTPUT -d 10.0.2.2 -p tcp --dport 22 -j DNAT --to-destination 10.0.2.2:2322
adb shell iptables -I OUTPUT -p udp --dport 6811 ! -d 10.0.2.2 -j DROP
```

`10.0.2.2` is this computer as the emulator sees it, `10.0.2.3` is the same computer again and would answer the search
first. Choose Wi-Fi as the network adapter.

What is different on Android:

- The app keeps its connections on the chosen adapter, or with Automatic on the one with a `169.254` address, also when
  that network has no internet. Downloads from GitHub use the network that has internet.
- A notification is shown during a change. It keeps the app running while the phone is locked.
- The Back key closes a dialog, goes from an app to the list and then leaves the app. During a change it does nothing.
- Android has no question about the local network for this app, so the explanation of it is left out. An app made for
  Android 17 would be asked; this one is made for Android 16 (`targetSdkVersion` 36).

## Tests

```sh
tools/dev/node.sh node --test "mobile/test/*.test.js"
```
