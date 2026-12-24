# SPDX-License-Identifier: GPL-3.0-only
# check the installed dial and the filter's face and compose both layouts with sample readings
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "art"))
from installed import CLOCK, TENTHS, Installed, column, empty_column, empty_row, frame, row, sectors

EMPTY = frame() | sectors(209, 55170, 8) | {217: 55320} | empty_row(218, 55282) | empty_row(222, 55250, TENTHS) | \
    empty_row(227, 55266) | empty_column(231)
IDS = {*range(55000, 55013), *range(55016, 55048), *range(55070, 55118), *range(55120, 55158), *range(55170, 55234),
       *range(55250, 55314), *range(55320, 55361)}


# the blue faces and then the orange ones light up more channels with every level
def check_faces(images):
    assert not images[55320].getbbox()
    for first, colder in ((55321, True), (55341, False)):
        light = []
        for index in range(first, first + 20):
            pixels = [pixel for pixel in images[index].getdata() if pixel[3] > 200]
            light.append(len(pixels))
            red, _, blue = (sum(channel) for channel in zip(*(pixel[:3] for pixel in pixels)))
            assert (blue > red) == colder
        assert light == sorted(light) and light[0] > 0


def main():
    page = Installed("page-gauges", EMPTY, IDS, set(EMPTY) - {201, *range(231, 252)})
    page.check_frame()
    page.check_glyphs((55016, 55032, 55250, 55266, 55282, 55298))
    page.same_size(217, range(55320, 55361))
    page.same_size(218, range(55298, 55310))
    page.same_size(242, range(55120, 55158))
    check_faces(page.images)
    page.preview({202: 55008, 217: 55329} | sectors(209, 55170, 8, 19) | row(218, 55282, "312") |
                 row(222, 55250, "18.4", TENTHS) | row(227, 55266, "24") | column(231, "286", "416", "187", 10, 16), "gauges")
    page.preview({202: 55009, 217: 55346} | sectors(209, 55170, 8, 37) | row(203, 55016, "08:42", CLOCK) |
                 row(218, 55298, "612") | row(222, 55250, "11.2", TENTHS) | row(227, 55266, "38") |
                 column(231, "421", "416", "187", 15, 16), "gauges-regenerating")
    print(len(page.images), "installed images verified")


if __name__ == "__main__":
    main()
