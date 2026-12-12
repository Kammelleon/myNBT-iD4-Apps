<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Engine temperatures

Open **Multimedia > Engine temperatures** to see coolant and engine oil in °C. Each bar spans 0–160 °C.
The segmented bars use the Boost Sport style. The number keeps the actual reading when the bar reaches either end.

## Warm-up display

| Gauge | Ready at | Basis |
|---|---:|---|
| Coolant | 90 °C | The lowest coolant control target in [BMW's N55 training manual, ST916](https://bmwtechinfo.bmwgroup.com/tech_training_manual/ST916%20N55%20Engine.pdf#page=92). |
| Engine oil | 85 °C | The oil default in [iDriveDeck's warm-up targets](https://github.com/inotbarnacle/iDriveDeck/blob/main/source/native/src/common/warm_units.h), in [oil, coolant, transmission order](https://github.com/inotbarnacle/iDriveDeck/blob/main/source/native/src/ipc/warm_frame.h). |

These are display references. **Cold** means the reading is below 80 °C with no measured rise.
**Warming** means the reading is below its Ready reference and either has reached 80 °C or is rising.
**Ready** means the reading has reached its reference. A missing or stale reading shows a dash.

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
<img src="../../docs/images/engine-temperatures-unavailable.png" width="376" alt="Oil temperature unavailable">
</p>

The PC previews use the app's painter on the Boost Sport backdrop with sample readings.
The optional third row stays hidden in the installed app until a transmission reading is supplied.
[Transmission preview](../../docs/images/engine-temperatures-transmission.png)

## Reading the bars

| Gauge | Red fill begins |
|---|---:|
| Coolant | 117 °C |
| Engine oil | 140 °C |

Blue means below 80 °C. Amber covers the range up to the red fill. These colors are visual guides. Follow the vehicle's own warnings.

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

The page tracks both properties while hidden. A visible page checks for a new frame every 150 ms.
On silence it asks CDS for the current value, at most once per 7.5 seconds per property, and waits
for a callback before asking again. Readings expire 15 seconds after delivery. An absent, null or
out-of-range field (outside −40 to 200 °C) clears that gauge. Malformed temperature messages clear
both. Each gauge keeps up to one history sample per second and starts a fresh history after 15 seconds
without a valid reading. Callback timestamps measure delivery time. CDS may return a cached value.

The installer arms a two-minute startup guard. An early restart or another load in the same boot disables
this page. Either USB port can veto startup with `disable_aacp.txt`. Reinstalling clears the guard flags.
**Save logs** exports `/fs/ram3/engine-temperatures-page.log`, including the first five CDS messages.

## Display and install

The separate GPL-3.0-only `temperature_panel` process draws a transparent 1024 by 374 PNG on the CPU.
The page publishes a bounded, versioned record in RAM with the current readings, warm-up status and visit stamp.
The painter draws when the picture changes and refreshes the running timer at most once per second.
It publishes complete PNGs up to 128 KiB. The page checks the visit stamp and checksum, then skips identical images.

BMW supplies the header, sidebar and Back. The page clears the image on entry, starts the painter and allows
one restart during that visit. Leaving withdraws the RAM request and stops the painter.
The iDrive session allows 40,000 image updates, with the last one reserved for clearing the panel.

Run `python -B tools/build/build_manager_payload.py --hmi-libs local/hmi-libs` with the
[build requirements](../../manager/README.md#building). The builder stages the QNX plugin, painter,
text archive, descriptors and symbol map under `build/payload/engine-temperatures/`.
Manager removes the old image archive during an update.

Run `tools/test/run_host_tests.sh` on Linux and `npm test` from the repository root.
In NBT iD4 Apps Manager, select **Engine temperatures**, install and restart the head unit.
The app has its own folder under `/var/opt/hmi/data/rw/Plugins/EngineTemperatures/`.

## Generate the previews

Use Pillow with the same Arial and Segoe UI fonts as Boost Sport. With `build/backdrop.png` from the
Boost Sport preview setup, run the following from the repository root. The host test also supports an
offline artwork fixture for systems without those fonts.

```sh
python -B apps/engine-temperatures/painter/artwork.py build/engine-temperatures/preview-art
mkdir -p build/engine-temperatures/previews
docker run --rm --network=none -v "$PWD:/src" -w /src/build/engine-temperatures/previews \
  qnx-open-host sh /src/apps/engine-temperatures/painter/test_host.sh /src/apps/engine-temperatures/painter
python -B apps/engine-temperatures/painter/previews.py
```

## License

The page, painter, artwork generator and installer are GPL-3.0-only under the [project terms](../../NOTICE.md).
The page does not link `platform/most-dsi`. Programs that link that client, including the separate
Boost reader, are subject to PolyForm Noncommercial 1.0.0 restrictions.

Based on NBT-iD4-Apps by Kamil Bugla (Kammelleon), https://github.com/Kammelleon
