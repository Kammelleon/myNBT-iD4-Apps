# SPDX-License-Identifier: GPL-3.0-only
# check the installed dial and compose both layouts with sample readings
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "art"))
from battery_panel import (AMPS, CHARGING, HOURS, NONE, SUPPLYING, BatteryPanel, column, empty_column, empty_row,
                           frame, row, sectors)

EMPTY = frame() | empty_row(203, 55282, AMPS) | sectors(209, 55170, 8) | empty_row(217, 55250, "000") | \
    empty_row(220, 55298, "000") | empty_column(223)
IDS = {*range(55000, 55009), *range(55032, 55048), *range(55070, 55118), *range(55120, 55158), *range(55160, 55164),
       *range(55170, 55234), *range(55250, 55314), *range(55400, 55416)}


def main():
    page = BatteryPanel("page-gauges", EMPTY, IDS, set(EMPTY) - {201, *range(223, 241)})
    page.check_frame()
    page.check_glyphs((55032, 55250, 55266, 55282, 55298))
    page.same_size(217, range(55266, 55278))
    page.same_size(233, range(55120, 55158))
    page.preview(frame(CHARGING) | row(203, 55282, "6.4", AMPS) | sectors(209, 55170, 8, 39) |
                 row(217, 55250, "82", "000") | row(220, 55298, "18", "000") |
                 column(223, "14.4", "32", "", NONE, 24, 27), "gauges")
    page.preview(frame(SUPPLYING) | row(203, 55282, "118.6", AMPS) | sectors(209, 55170, 8, 16) |
                 row(217, 55266, "34", "000") | row(220, 55298, "-4", "000") |
                 column(223, "12.1", "0", "12", HOURS, 8), "gauges-supplying")
    print(len(page.images), "installed images verified")


if __name__ == "__main__":
    main()
