<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- the driven axles over the head unit's own car render, the xDrive function and the drive -->

# xDrive

Select **xDrive** in Apps Manager and open **Vehicle information > xDrive** in iDrive.
The page shows the head unit's own x-ray render of the F11 Touring with the driven axles lit in blue,
xDrive On or Off for the transfer case function in DSC and, in grey below, whether all four or only the rear
wheels are driven. The texts, the separator under xDrive and the On and Off radio buttons are iDrive's own, in
its own font; the page only fills them.
It cannot switch the drive mode or clear faults.

![The light for all-wheel drive, without the car render and texts of the head unit](../../docs/images/xdrive.png)

## The car render

The render is image `59414` in the head unit's own `images-vehicle.db`. The page names it and iDrive shows it
from there, so neither this repository nor the package holds it. The preview above therefore shows only the
light, the one image the page brings. The same render appears for every vehicle. Software with another image under that number
would show that image instead.

## Reading the display

| Field | Source | Meaning |
| --- | --- | --- |
| Drive and light | LMV `4003` | **All-wheel drive.** lights both axles, the shafts and the transfer case when LMV estimates at least 10 Nm on the front axle in either direction. **Rear-wheel drive.** lights the rear axle and shaft below that. |
| xDrive On / Off | DSC `DBE1` | `01` ticks On and `00` ticks Off for the transfer case function in DSC. Other values tick neither. |

Byte numbers start at one after the diagnostic response header. LMV's front axle estimate is an unsigned
big-endian value in Nm with a 2500 Nm offset, followed by its quality. Only valid permanent (`01`, `02`) or
temporary (`09`, `0A`) quality counts, up to 9999 Nm. Otherwise the drive reads **No xDrive data.** and no
axle is lit. **Not supported in this car.** appears when the control units do not match.

The light follows the estimate of the moment. At steady speed LMV may send little torque forward, so the page
can read **Rear-wheel drive.** with xDrive On. Off applies only to the transfer case function and does not by
itself confirm rear-wheel drive or the state of stability control.

## Data path

The page checks the three diagnostic indices on each visit. Live readings require DSC `0F1BD0`, LMV
`0F1480` and EGS `0F14B0`. Other combinations show **Not supported in this car.** Missing or refused identification
prevents live requests.

The [Sport reader](../../platform/sport-reader/README.md) polls the [fixed channels](reader/files.cpp)
in turn. It shares the other pages' lock. Samples arrive at different times. Each live field expires
independently after 1800 ms. A refusal stops polling that field for the visit. Re-entry clears the screen.
The [startup and display guards](../../platform/sport-page/README.md) apply to this page.

**Save logs** in the Manager collects the diagnostic reader log and page log. The six low bits of
`fresh` mark the DSC, LMV and EGS indices, DSC function, LMV request and LMV actual torque, in that order.
An unset bit means the logged raw value is unavailable or expired. Timestamps use monotonic milliseconds.
The page logs changes to status and reported torque. It does not record every requested torque variation
or request a VIN.

## Build and check

From the repository root with the usual QNX toolchain, framework libraries and Pillow installed, run

```sh
python -B apps/xdrive/build.py
python -B apps/xdrive/panel/test_panel.py
node apps/xdrive/installer/stage.js
node tools/test/sport_package.js xdrive
npm test
```

The host suite checks identification, channel widths, independent expiry, refusals, quality, the drive,
the ticks and page re-entry. The Manager's QNX suite checks installation and removal.

## References

The [LMV_01 tables](https://github.com/emdzej/ediabasx-docs-sgbd/blob/b644de8fbfbb4b207f57794e3c7894dc1dc58627/docs/sgbd/lmv_01.md)
define separate qualifiers for the request, its source ECU and actual torque. They do not define `E8`.
The [NBTxDrive compatibility table](https://github.com/SFGtoha/NBTxDrive/blob/7786a73a76b6005d507289051fd15ffe06c772f0/COMPATIBILITY.md)
lists the same combination of controller indices.
