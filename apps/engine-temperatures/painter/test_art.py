# SPDX-License-Identifier: GPL-3.0-only
# provide deterministic tile data for offline tests without Windows typefaces
from pathlib import Path
import sys

from layout import BAR_HEIGHT, BAR_WIDTH, LEFT, TILT, pack


class Tile:
    def __init__(self, width, height, rgba):
        self.size = width, height
        self.rgba = rgba

    def tobytes(self):
        return bytes(self.rgba) * (self.size[0] * self.size[1])


def assets():
    paper = (234, 237, 243, 255)
    for name in ("coolant", "engine_oil", "transmission"):
        yield name, LEFT, 5, [Tile(225, 34, paper)], 1
    digits = [Tile(28, 33, (i * 20, 210, 230, 255)) for i in range(12)]
    yield "digits", 830, 5, digits, 4
    yield "degrees", 944, 8, [Tile(36, 27, paper)], 1
    for i, name in enumerate(("blue", "amber", "red"), 1):
        off = Tile(BAR_WIDTH, BAR_HEIGHT, (40, 40, 40, 255))
        lit = Tile(BAR_WIDTH, BAR_HEIGHT, (80 * i, 80, 80, 255))
        yield name, LEFT, 39, [off, lit], TILT
    yield "ticks", LEFT - 12, 63, [Tile(BAR_WIDTH + 24, 21, paper)], 1
    chars = [Tile(23, 24, (ch * 2, 100, 100, 255)) for ch in range(96)]
    yield "letters", 0, 0, chars, 1


if __name__ == "__main__":
    pack(Path(sys.argv[1]), assets(), (10,) * 96)
