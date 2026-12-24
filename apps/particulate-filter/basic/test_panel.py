# SPDX-License-Identifier: GPL-3.0-only
# check the installed bars and columns and compose both layouts with sample readings
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "art"))
from installed import CLOCK, TENTHS, Installed, empty_row, frame, row

EMPTY = frame() | empty_row(209, 55032, "00000") | {214: 55100, 215: 55190} | empty_row(216, 55080)
for model in (220, 225, 230, 235):
    EMPTY |= {model: 55240} | empty_row(model + 1, 55080)
EMPTY |= {240: 55253, 246: 55280, 251: 55280, 256: 55280} | empty_row(241, 55048, TENTHS) | empty_row(247, 55048) | \
    empty_row(252, 55048)
IDS = {*range(55000, 55013), *range(55016, 55096), *range(55100, 55182), *range(55190, 55232), *range(55240, 55279),
       *range(55280, 55346)}
PAST = {220: 55248, 225: 55247, 230: 55249, 235: 55248} | row(221, 55080, "418") | row(226, 55080, "372") | \
    row(231, 55080, "460") | row(236, 55080, "398") | row(216, 55080, "416") | {215: 55208}


# every level of a bar lights one more segment and its first image none
def check_levels(images, base, levels, sets):
    for first in range(base, base + sets * (levels + 1), levels + 1):
        shown = [images[first + i] for i in range(levels + 1)]
        assert len({image.size for image in shown}) == 1 and len({image.tobytes() for image in shown}) == levels + 1
        light = [sum(image.convert("L").getdata()) for image in shown]
        assert light == sorted(light)
        assert shown[0].tobytes() == images[base].tobytes()


def main():
    page = Installed("page", EMPTY, IDS, set(EMPTY) - {201, *range(241, 257)})
    page.check_frame()
    page.check_glyphs((55016, 55032, 55048, 55064, 55080))
    page.same_size(215, range(55190, 55232))
    page.same_size(247, range(55064, 55076))
    for base, levels, sets in ((55100, 40, 2), (55240, 12, 3), (55280, 32, 2)):
        check_levels(page.images, base, levels, sets)
    page.preview(PAST | {202: 55008, 214: 55111, 240: 55259, 246: 55295, 251: 55292, 256: 55284} |
                 row(209, 55032, "286", "00000") | row(241, 55048, "18.4", TENTHS) | row(247, 55048, "312") |
                 row(252, 55048, "24"), "basic")
    page.preview(PAST | {202: 55009, 214: 55158, 240: 55274, 246: 55289, 251: 55337, 256: 55286} |
                 row(203, 55016, "08:42", CLOCK) | row(209, 55032, "421", "00000") | row(241, 55048, "11.2", TENTHS) |
                 row(247, 55064, "612") | row(252, 55048, "38"), "basic-regenerating")
    print(len(page.images), "installed images verified")


if __name__ == "__main__":
    main()
