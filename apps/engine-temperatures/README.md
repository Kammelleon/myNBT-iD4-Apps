<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Engine temperatures

Open **Multimedia > Engine temperatures** to see coolant and engine oil in °C. Each bar spans 0–160 °C.
The white tip follows the reading. The number keeps the actual reading even when the bar reaches an end
of the scale.

![Engine temperatures with simulated 95 °C coolant and 105 °C oil](../../docs/images/engine-temperatures.png)

<p>
<img src="../../docs/images/engine-temperatures-cold.png" width="376" alt="Cold engine: coolant 40 °C and oil 35 °C">
<img src="../../docs/images/engine-temperatures-hot.png" width="376" alt="Hot engine: coolant 118 °C and oil 140 °C">
</p>

<sub>Cold (40 / 35 °C), normal (95 / 105 °C) and hot (118 / 140 °C), in the NBT emulator.</sub>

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

The page subscribes to CDS `engine.temperature` three seconds after startup, with a one-second interval.
Classic HmiMain3D formats the two values as `{"temperature":{"engine":95,"oil":105}}`.
It subtracts 48 from each vehicle byte before formatting. Use the resulting signed integers directly.
See the [CDS property table](https://bimmergestalt.github.io/BMWConnectedAnalysis/cds/) for a Celsius example.
The app sends no diagnostic requests and needs no separate reader.

The page refreshes changed readings every 500 ms while visible. After 7.5 seconds of silence it asks CDS
for the current value, at most once per 7.5 seconds. After 15 seconds without a response both gauges show
`--`. An absent, null or out-of-range field (outside −40 to 200 °C) clears that gauge. Malformed messages
clear both. A callback timestamp indicates delivery time. CDS may return a cached value.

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
