# SPDX-License-Identifier: GPL-3.0-only
# check the installed filter with its slices and compose both layouts with sample readings
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "art"))
from installed import CLOCK, TENTHS, Installed, column, empty_column, empty_row, frame, row, sectors

EMPTY = frame() | {209: 55170} | sectors(210, 55180, 6, steps=4) | empty_row(216, 55032) | \
    empty_row(220, 55032, TENTHS) | empty_row(225, 55032) | empty_column(229)
IDS = {*range(55000, 55013), *range(55016, 55064), *range(55070, 55118), *range(55120, 55158), 55170, *range(55180, 55252)}


# every step lights more of a slice, and it stays lit when the front has moved on
def check_slices(images):
    for base in (55180, 55216):
        for i in range(6):
            states = [images[base + 6*i + k] for k in range(6)]
            assert len({image.size for image in states}) == 1 and not states[0].getbbox()
            light = [sum(alpha > 200 for alpha in image.getchannel("A").getdata()) for image in states]
            assert light == sorted(set(light)), (base, i, light)


def main():
    page = Installed("page-bars", EMPTY, IDS, set(EMPTY) - {201, *range(229, 250)})
    page.check_frame()
    page.check_glyphs((55016, 55032, 55048))
    page.same_size(216, range(55048, 55060))
    page.same_size(240, range(55120, 55158))
    check_slices(page.images)
    page.preview({202: 55008} | row(216, 55032, "312") | row(220, 55032, "18.4", TENTHS) | row(225, 55032, "24") |
                 sectors(210, 55180, 6, 11, 4) | column(229, "286", "416", "187", 10, 16), "bars")
    page.preview({202: 55009} | row(203, 55016, "08:42", CLOCK) | row(216, 55048, "612") |
                 row(220, 55032, "11.2", TENTHS) | row(225, 55032, "38") | sectors(210, 55216, 6, 7, 4) |
                 column(229, "421", "416", "187", 15, 16), "bars-regenerating")
    print(len(page.images), "installed images verified")


if __name__ == "__main__":
    main()
