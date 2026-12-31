<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- map, exhaust flap and cooling of an engine flashed with MHD, from the iDrive screen -->

# MHD

**Vehicle information > MHD** changes what an MHD tune lets you change while the car is running: map 1 to 4, the
exhaust flap and maximum cooling. The buttons and texts are iDrive's own.

![The MHD page on the head unit: an icon each for maps, cooling and exhaust flap, and the maps with the active one marked](../../docs/images/mhd.png)

> [!WARNING]
> Nobody has confirmed this app on an original NBT yet. The requests come from MHD's own Android app and from an app
> for NBT Evo; whether the original NBT passes them on to the engine unit is not known.
>
> A map can need better fuel than what is in the tank, and the wrong one can damage the engine. The page reads the active
> map on an N55 with engine unit `0F1910` only. With another one, look in the MHD app after a change.

## What it needs

- An engine flashed with MHD whose tune has the feature: more than one map, flap control or Max Cooling. An engine
  unit without it refuses the request and the page shows **This MHD tune cannot do that.**
- An N55 (engine unit `0F13F0` or `0F1910`) or an S55 (`0F1EA0`), recognised by the software index in DID `F150`.
  With any other engine unit nothing is sent.

## The page

The icons on the left are the maps (flag), the cooling (fan) and the exhaust flap. Turn the knob to one and press it: its
list opens beside it with the knob on the first entry. Turn back past the first entry to return to the icons. The
orange edge marks the open tab, and the icon of the flap shows the last position that was accepted during this visit.

The flag and the fan are the head unit's own icons, which the page names by their numbers. The page does not use
iDrive's own toolbar, because the knob cannot reach a list beside it.

| Button | Request to the engine unit | Before it is sent |
| --- | --- | --- |
| Map 1 to 4 | `2F 01 00` to `2F 01 03` | the car stands still |
| Exhaust flap Automatic, Open, Closed | `2F 02 00`, `2F 02 01`, `2F 02 02` | nothing |
| Cooling Normal | `2F 03 00` | nothing |
| Cooling Maximum | `2F 03 01` | the engine runs |

A map changes with one press. The speed is read just before the request leaves, and a report of a rolling car until then
takes it back. Stay stopped until the page shows the result.
### The active map

With engine unit `0F1910` the page reads the active map when it opens and marks it in the list, as **Map 2 - active**.
After a change it is read again, up to three times, and the page says which map the engine unit really has. A map changed
elsewhere, as with the buttons on the steering wheel, shows when the page is opened again.

| Request | Answer |
| --- | --- |
| `23 24 80 1F FA 40 00 04` | `MHD2`, or nothing more is read |
| `23 24 8F E8 00 4B 00 01` | the highest map from 0: 3 with four maps, 0 without a MultiMap |
| `23 24 8F E8 00 45 00 01` | the active map, 0 to 3 |

These are the reads of MHD's own Android app, recorded on an N55 before and after a MultiMap was flashed. Without a
MultiMap the page says so and a press on a map sends nothing. Other engine software may keep them elsewhere, so it is not
asked.

Maximum cooling runs the fan and the electric water pump at full power, which is loud and loads the battery, so
switch it back to **Normal** afterwards.

## What the page says

| Text | Meaning |
| --- | --- |
| **Map 2 is active.** | read from the engine unit |
| **The map did not change.** | the engine unit accepted the request and still has another map |
| **No MultiMap is flashed.** | there is only one map, so nothing is sent |
| **Map 2 accepted. Check it in MHD.** | the engine unit confirmed the request, and the active map cannot be read |
| **This MHD tune cannot do that.** | the engine unit does not know the request |
| **The engine unit refused it now.** | it knows the request and does not allow it at the moment |
| **No clear answer. Check it yourself.** | the request left and no answer that fits came back |
| **Another request is running.** | one of another tab, whose result stands there |
| **No answer from the engine.** | the engine unit did not name itself, or the head unit had no answer from it |

No reading tells how the fan runs or where the flap is.

## Data path

A press starts `nbt_mhd <button> <until_ms> <id>`, and opening the page starts `nbt_mhd look ...`, which only reads. It takes the lock that every diagnostic reader uses, reads the
engine unit's software index, checks the condition in the table and sends the request once. It never repeats one. A
request that could not leave within six seconds is not sent. The outcome, `<id> <outcome>`, goes to
`/fs/ram3/mhd-outcome`. The shared code is in `platform/engine-control/` and `platform/control-page/`.

**Save logs** in the Manager collects the page log and the reader log, which holds every question with its time and
answer. No VIN is read.

## Build and check

```sh
python -B apps/mhd/build.py
node apps/mhd/installer/stage.js
node tools/test/sport_package.js mhd
npm test
```
