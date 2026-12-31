# SPDX-License-Identifier: GPL-3.0-only
# what a diesel adds to the page: its backdrops, blanks for what a car lacks
from PIL import Image

from images import words


def pack_diesel(g):
    g.pack("DIESEL", [words(False, False, True)])
    g.pack("DIESEL_SPLIT", [words(True, False, True)])
    g.pack("DIESEL_MANUAL", [words(False, True, True)])
    g.pack("DIESEL_SPLIT_MANUAL", [words(True, True, True)])
    g.pack("NO_FLAP", [Image.new("RGBA", (170, 34))])
    g.pack("NO_DRIVE", [Image.new("RGBA", (150, 34))])
    g.pack("NO_WATER_TARGET", [Image.new("RGBA", (312, 42))])
