# SPDX-License-Identifier: GPL-3.0-only
# for the panels' tests: M Gauges and M Bars have the same models, only the images of the level differ
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from installed import Installed, empty_row, row, sectors

BAR, PSI = "0.00", "000"
SHARED = {*range(55000, 55008), *range(55010, 55026), *range(55030, 55078), *range(55080, 55096), *range(55100, 55116)}


def pressure(model, base, text=None, psi=False):
    if text is None:
        return empty_row(model, base, BAR) | empty_row(model + 4, base, PSI, False)
    if psi:
        return empty_row(model, base, BAR, False) | row(model + 4, base, text, PSI)
    return row(model, base, text, BAR) | empty_row(model + 4, base, PSI, False)


class PressurePanel(Installed):
    def __init__(self, folder, levels):
        self.levels = levels
        empty = self.scene([None] * 3) | empty_row(232, 55010, "000") | empty_row(241, 55010)
        super().__init__(ROOT / "build/oil-pressure", "OilPressure", folder, empty, SHARED | {*range(levels, levels + 120), *range(55400, 55603)},
                         set(empty) - {201, *range(232, 251)})

    # pressures: now, the lowest and the highest; lit: of the level, the oil and the engine speed
    # aim: the image of the target's words and the blade that stands for it, from 1
    def scene(self, pressures, imperial=False, word=0, lit=(0, 0, 0), aim=(202, 0)):
        shown = {200: 55000 + imperial, 201: 55002 + imperial, 202: 55004 + word}
        shown |= sectors(203, self.levels, 8, lit[0]) | sectors(235, 55030, 6, lit[1]) | sectors(245, 55030, 6, lit[2])
        shown[251] = 55400 + aim[0]
        for i in range(8):
            own = aim[1] - 6 * i
            shown[252 + i] = self.levels + 64 + 7 * i + (own if 0 < own <= 6 else 0)
        for i, text in enumerate(pressures):
            shown |= pressure(211 + 7 * i, 55100 if i else 55080, text, imperial)
        return shown

    def verify(self, name):
        self.check_glyphs((55010, 55080, 55100))
        for first, count in ((55000, 2), (55002, 2), (55004, 4)):
            images = [self.images[first + i] for i in range(count)]
            assert len({image.size for image in images}) == 1 and len({image.tobytes() for image in images}) == count
        self.preview(self.scene(["3.6", "1.8", "4.4"], lit=(22, 17, 13), aim=(60, 36)) | row(232, 55010, "93", "000") |
                     row(241, 55010, "2500"), name)
        self.preview(self.scene(["104", "36", "110"], True, lit=(42, 17, 35)) | row(232, 55010, "199", "000") |
                     row(241, 55010, "6850"), name + "-imperial")
        self.preview(self.scene(["0.0", None, None], word=3) | row(232, 55010, "-5", "000") | row(241, 55010, "0"),
                     name + "-off")
        print(len(self.images), "installed images verified")
