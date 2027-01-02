# SPDX-License-Identifier: GPL-3.0-only
# the long bar under the pressure, and below it the lowest and the highest value
from art import BAND, EXTREMES, NOW, SPOT, backdrops, tile
from drawn_panel import DrawnPanel
from numbers_row import Glyphs

LARGE, SMALL = Glyphs(104), Glyphs(66)
BANDS = 55200


class Panel(DrawnPanel):
    def generate(self, target):
        self.frame(backdrops(), (330, 27, 21), (116, 0))
        self.level(BANDS, BAND, SPOT)
        self.aim(BANDS, BAND, tile, SPOT, (150, 78))
        places = [(right, right, baseline) for right, baseline in (NOW, *EXTREMES)]
        self.pressures(LARGE, SMALL, places)
        return self.save(target)
