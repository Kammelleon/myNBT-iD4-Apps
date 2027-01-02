# SPDX-License-Identifier: GPL-3.0-only
# for the panels' tests: the parts of the page that its drawn styles share
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from installed import CLOCK, TENTHS, Installed, empty_row, row, sectors


def frame(state=0):
    return {200: 55000, 201: 55002, 202: 55004 + state} | empty_row(203, 55016, CLOCK, False)


def column(model, since="", average="", count="", lit=0, mark=0):
    return row(model, 55032, since, "00000") | sectors(model + 5, 55070, 6, lit) | {model + 11: 55120 + mark} | \
        row(model + 12, 55032, average) | row(model + 16, 55032, count, "00000")


def empty_column(model):
    return empty_row(model, 55032, "00000") | sectors(model + 5, 55070, 6) | {model + 11: 55120} | \
        empty_row(model + 12, 55032) | empty_row(model + 16, 55032, "00000")


class FilterPanel(Installed):
    def __init__(self, *checked):
        folder, empty, ids, beside = checked
        # 55401 is the button's orange picture
        super().__init__(ROOT / "build/particulate-filter", "ParticulateFilter", folder, empty, ids | {55401}, beside)

    def check_frame(self):
        for left in (55000, 55002):
            assert self.images[left].size == self.images[left + 1].size
            assert self.images[left].tobytes() != self.images[left + 1].tobytes()
        words = [self.images[55004 + i] for i in range(9)]
        assert len({image.size for image in words}) == 1 and not words[0].getbbox()
        assert len({image.tobytes() for image in words}) == 9
