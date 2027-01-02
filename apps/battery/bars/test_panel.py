# SPDX-License-Identifier: GPL-3.0-only
# check the installed battery with its slices and compose both layouts with sample readings
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "art"))
from battery_panel import (AMPS, CHARGING, HOURS, NONE, SUPPLYING, BatteryPanel, column, empty_column, empty_row,
                           frame, row, sectors)


# the current behind the state's word
def current(amps=None):
    shown = empty_row(203, 55016, AMPS, False) if amps is None else row(203, 55016, amps, AMPS)
    return shown | {209: 55010 + (amps is not None)}


EMPTY = frame() | current() | {210: 55170} | sectors(211, 55200, 6, steps=4) | empty_row(217, 55048, "000") | \
    empty_row(220, 55032, "000") | empty_column(223)
IDS = {*range(55000, 55009), 55010, 55011, *range(55016, 55064), *range(55070, 55118), *range(55120, 55158), *range(55160, 55164),
       55170, *range(55180, 55196), *range(55200, 55272), *range(55400, 55416)}


# every step lights more of a slice, and it stays lit without the bright front when that has moved on
def check_slices(images):
    for base in (55200, 55236):
        for i in range(6):
            states = [images[base + 6*i + k] for k in range(6)]
            assert len({image.size for image in states}) == 1 and not states[0].getbbox()
            light = [sum(alpha > 200 for alpha in image.getchannel("A").getdata()) for image in states]
            assert light[:5] == sorted(set(light[:5])) and light[5] > light[4] * .98, (base, i, light)


def main():
    page = BatteryPanel("page-bars", EMPTY, IDS, set(EMPTY) - {201, *range(223, 241)})
    page.check_frame()
    page.check_glyphs((55016, 55032, 55048, 55180))
    page.same_size(217, range(55180, 55192))
    page.same_size(233, range(55120, 55158))
    page.same_size(240, range(55160, 55164))
    check_slices(page.images)
    page.preview(frame(CHARGING) | current("6.4") | sectors(211, 55200, 6, 20, 4) | row(217, 55048, "82", "000") |
                 row(220, 55032, "18", "000") | column(223, "14.4", "32", "", NONE, 24, 27), "bars")
    page.preview(frame(SUPPLYING) | current("118.6") | sectors(211, 55236, 6, 8, 4) | row(217, 55180, "34", "000") |
                 row(220, 55032, "-4", "000") | column(223, "12.1", "0", "12", HOURS, 8), "bars-supplying")
    print(len(page.images), "installed images verified")


if __name__ == "__main__":
    main()
