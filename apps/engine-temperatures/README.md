<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Engine temperatures

Open **Multimedia > Engine temperatures** to see coolant and engine oil in °C. Each bar spans 0–160 °C.
The white tip follows the reading. The number keeps the actual reading even when the bar reaches an end
of the scale.

## Warm-up display

| Gauge | Ready at | Basis |
|---|---:|---|
| Coolant | 90 °C | The lowest coolant control target in [BMW's N55 training manual, ST916](https://bmwtechinfo.bmwgroup.com/tech_training_manual/ST916%20N55%20Engine.pdf#page=92). |
| Engine oil | 85 °C | The oil default in [iDriveDeck's warm-up targets](https://github.com/inotbarnacle/iDriveDeck/blob/main/source/native/src/common/warm_units.h), in [oil, coolant, transmission order](https://github.com/inotbarnacle/iDriveDeck/blob/main/source/native/src/ipc/warm_frame.h). |

These are display references. **Cold** means the reading is below 80 °C with no measured rise.
**Warming** means the reading is below its Ready reference and either has reached 80 °C or is rising.
**Ready** means the reading has reached its reference. A missing or stale reading shows `--`.

The trend is a least-squares fit over the last two minutes of delivered readings. It needs six valid
samples spanning at least one minute and shows slopes of at least 0.2 °C/min in either direction.
During Warming, a rising trend projects the time to the reference, rounded to the nearest minute.
A projection below one minute shows **under 1 min**. Projections above 30 minutes are hidden.

**Engine running** measures elapsed time from the first positive RPM in this iDrive session. The
line is blank until then and while RPM reports a stop or becomes unavailable. On restart it counts
from the original start, including the stop. When both readings first reach Ready with fresh positive
RPM, **Warm after** freezes that elapsed time for the rest of the session.

![Both gauges Warming with a rising trend and time estimates](../../docs/images/engine-temperatures.png)

<p>
<img src="../../docs/images/engine-temperatures-cold.png" width="376" alt="Both gauges Cold with the engine running timer">
<img src="../../docs/images/engine-temperatures-hot.png" width="376" alt="Both gauges Ready with the frozen warm-up time">
</p>

<sub>Cold, Warming and Ready in the NBT emulator with simulated temperature and RPM callbacks.</sub>

## Reading the bars

| Gauge | Red fill begins |
|---|---:|
| Coolant | 117 °C |
| Engine oil | 140 °C |

Blue means below 80 °C. Amber covers the range up to the red fill. The dark red segments at the right
show the high end of each scale. These colors are visual guides. Follow the vehicle's own warnings.

[BMW N55 training, engine cooling](https://bmwtechinfo.bmwgroup.com/tech_training_manual/ST916%20N55%20Engine.pdf#page=92)
gives coolant targets from 90 to 108 °C and component protection from 117 °C. The 80 °C color change and
the early red oil indication at 140 °C are display choices. BMW's [component protection table](https://bmwtechinfo.bmwgroup.com/tech_training_manual/ST916%20N55%20Engine.pdf#page=93)
starts at 150 °C for oil.

## Data and startup

The page subscribes to CDS `engine.temperature` (one-second interval) and `engine.RPMSpeed`
(200 ms interval) three seconds after startup.
Classic HmiMain3D formats the two values as `{"temperature":{"engine":95,"oil":105}}`.
It subtracts 48 from each vehicle byte before formatting. Use the resulting signed integers directly.
See the [CDS property table](https://bimmergestalt.github.io/BMWConnectedAnalysis/cds/) for a Celsius example.
The app sends no diagnostic requests and needs no separate reader.

The page tracks both properties while hidden and refreshes the display every 500 ms while visible.
On silence it asks CDS for the current value, at most once per 7.5 seconds per property, and waits
for a callback before asking again. Readings expire 15 seconds after delivery. An absent, null or
out-of-range field (outside −40 to 200 °C) clears that gauge. Malformed temperature messages clear
both. Each gauge keeps up to one history sample per second and starts a fresh history after 15 seconds
without a valid reading. Callback timestamps measure delivery time. CDS may return a cached value.

The installer arms a two-minute startup guard. An early restart or another load in the same boot disables
this page. Either USB port can veto startup with `disable_aacp.txt`. Reinstalling clears the guard flags.
**Save logs** exports `/fs/ram3/engine-temperatures-page.log`, including the first five CDS messages.

## Build and install

Run `python tools/build/build_manager_payload.py` from the repository root with the [build requirements](../../manager/README.md#building).
Run `python apps/engine-temperatures/page/page_layout.py` after layout changes to regenerate the XML.
The builder creates the QNX library, text and image archives, checks imports and stages the payload under
`build/payload/engine-temperatures/`. The images share a 64-color palette with transparent index zero.

Run `tools/test/run_host_tests.sh` on Linux and `npm test` from the repository root. In NBT iD4 Apps Manager,
select **Engine temperatures**, install and restart the head unit. The app has its own folder under
`/var/opt/hmi/data/rw/Plugins/EngineTemperatures/`.

## License

The page, artwork generator and installer are GPL-3.0-only under the [project terms](../../NOTICE.md).
The page does not link `platform/most-dsi`. Programs that link that client, including the separate
Boost reader, are subject to PolyForm Noncommercial 1.0.0 restrictions.

Based on NBT-iD4-Apps by Kamil Bugla (Kammelleon), https://github.com/Kammelleon
