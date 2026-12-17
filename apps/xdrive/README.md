<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- xDrive status and the meaning of each diagnostic field -->

# xDrive

Select **xDrive** in Apps Manager and open **Vehicle info > xDrive** in iDrive.
The page reports the torque distribution control function. It cannot change the drive mode or clear faults.
The axle drawing is a fixed illustration. The page has no measurement of clutch position or front axle torque.

![xDrive with sample status bytes](../../docs/images/xdrive.png)

## Reading the display

The page checks the three diagnostic indices on each visit. It requests live readings only for
DSC `0F1BD0`, LMV `0F1480` and EGS `0F14B0`. Another combination shows its indices and **Unknown**.
An incomplete or refused read never counts as a matching controller.

| Display | DSC function | LMV target qualifier | Meaning |
| --- | --- | --- | --- |
| ON | 01 | 20 | The function is enabled and LMV reports a request to apply target torque. |
| OFF | 00 | 28 or 70 | The function is inactive. LMV reports an opening request or a rear-drive target. |
| OFF with E8 | 00 | E8 | The function is inactive. Axle state remains unknown. |
| Standby | Any | E0 | No active torque request. |
| Fallback | Any | 60, 61 or 62 | LMV reports backup control. |
| Unknown | Other combinations | | The page cannot interpret the pair. |
| No data | | | At least one reading is missing, refused, stale or too far apart in time. |

The **ECU** field is the source controller qualifier. The page only shows ON or OFF when it is `01`
(normal operation). An ON or OFF label does not establish roadworthiness or the state of stability control.
Use vehicle diagnostics for fault details.

## Data path

The page requests the fixed channels in [reader/files.cpp](reader/files.cpp) through the shared
[Sport reader](../../platform/sport-reader/README.md). Each request reads one identifier.
The page takes a single byte from DSC and the last two bytes from a four-byte LMV data field.
It drops live samples after 1,800 ms and requires a pair within 950 ms. A new visit clears the entire display.
The reader shares its lock with the other pages. It has no install-time channel overrides.

**Save logs** in the Manager collects the diagnostic reader log and page log. On a change, the page logs
the three indices, both raw values and their monotonic timestamps. The low five bits of `fresh` mark
DSC ID, LMV ID, EGS ID, DSC function and LMV target, in that order. A clear bit means the corresponding
value is missing or expired. Use the timestamps to check the separation between the two replies.
No VIN is requested. The [startup and display guards](../../platform/sport-page/README.md) apply to this page.

## Build and check

From the repository root with the usual QNX toolchain, framework libraries and Pillow installed, run

```sh
python -B apps/xdrive/build.py
python -B apps/xdrive/panel/test_panel.py
node apps/xdrive/installer/stage.js
node tools/test/sport_package.js xdrive
npm test
```

The host suite exercises the ID filter, bounds, fresh and stale pairs, refusal and page re-entry.
The Manager's QNX suite covers installation and removal. Neither suite establishes ECU behavior.

## References

The controller combination and the E8 comparison come from the
[NBTxDrive compatibility table](https://github.com/SFGtoha/NBTxDrive/blob/7786a73a76b6005d507289051fd15ffe06c772f0/COMPATIBILITY.md)
and [its status display](https://github.com/SFGtoha/NBTxDrive/blob/7786a73a76b6005d507289051fd15ffe06c772f0/src/idrive/xdrive_plugin.cpp#L94-L104).
The [LMV_01 tables](https://github.com/emdzej/ediabasx-docs-sgbd/blob/b644de8fbfbb4b207f57794e3c7894dc1dc58627/docs/sgbd/lmv_01.md)
distinguish the target qualifier from the source ECU qualifier. They do not define E8 as a target qualifier.
