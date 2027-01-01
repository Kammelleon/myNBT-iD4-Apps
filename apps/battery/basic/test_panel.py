# SPDX-License-Identifier: GPL-3.0-only
# check the installed bars and compose both layouts with sample readings
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "art"))
from battery_panel import AMPS, CHARGING, HOURS, NONE, SUPPLYING, VOLTS, BatteryPanel, empty_row, frame, row

EMPTY = frame() | empty_row(203, 55032, "000") | {206: 55100} | empty_row(207, 55064, AMPS) | \
    empty_row(213, 55064, "000") | empty_row(216, 55064, "000") | {219: 55230} | empty_row(220, 55064, VOLTS) | \
    {224: 55190} | empty_row(225, 55064, VOLTS) | {229: 55190} | empty_row(230, 55064, "000") | {233: 55190}
IDS = {*range(55000, 55009), *range(55032, 55080), *range(55100, 55182), *range(55190, 55223), *range(55230, 55234), *range(55400, 55416)}


# every level of a bar lights one more segment and its first image none
def check_levels(images, base, levels, sets):
    for first in range(base, base + sets * (levels + 1), levels + 1):
        shown = [images[first + i] for i in range(levels + 1)]
        assert len({image.size for image in shown}) == 1 and len({image.tobytes() for image in shown}) == levels + 1
        light = [sum(image.convert("L").getdata()) for image in shown]
        assert light == sorted(light) and shown[0].tobytes() == images[base].tobytes()


def main():
    page = BatteryPanel("page", EMPTY, IDS, set(EMPTY) - {201, *range(220, 234)})
    page.check_frame()
    page.check_glyphs((55032, 55048, 55064))
    page.same_size(203, range(55048, 55060))
    page.same_size(219, range(55230, 55234))
    check_levels(page.images, 55100, 40, 2)
    check_levels(page.images, 55190, 32, 1)
    page.preview(frame(CHARGING) | row(203, 55032, "82", "000") | {206: 55133} | row(207, 55064, "6.4", AMPS) |
                 row(213, 55064, "18", "000") | empty_row(216, 55064, "000", False) | {219: 55230 + NONE} |
                 row(220, 55064, "14.4", VOLTS) | {224: 55212} | row(225, 55064, "14.6", VOLTS) | {229: 55213} |
                 row(230, 55064, "32", "000") | {233: 55195}, "basic")
    page.preview(frame(SUPPLYING) | row(203, 55048, "34", "000") | {206: 55155} | row(207, 55064, "118.6", AMPS) |
                 row(213, 55064, "-4", "000") | row(216, 55064, "12", "000") | {219: 55230 + HOURS} |
                 row(220, 55064, "12.1", VOLTS) | {224: 55197} | row(230, 55064, "0", "000"), "basic-supplying")
    print(len(page.images), "installed images verified")


if __name__ == "__main__":
    main()
