# SPDX-License-Identifier: GPL-3.0-only
# the captions that lie over the filter and point to where each value is measured
from PIL import Image, ImageDraw

from slanted import FINE, caption, flat, stripes, write


def leader(image, points):
    large = Image.new("RGBA", (image.width * FINE, image.height * FINE))
    draw = ImageDraw.Draw(large)
    draw.line([(x * FINE, y * FINE) for x, y in points], (255, 255, 255, 105), 5)
    x, y = (at * FINE for at in points[-1])
    draw.ellipse([x-14, y-14, x+14, y+14], (255, 255, 255, 230))
    image.alpha_composite(large.resize(image.size, Image.Resampling.LANCZOS))


def backdrop(fahrenheit):
    image = Image.new("RGBA", (690, 374))
    stripes(image, 8, 10)
    caption(image, "EXHAUST", 128, 86, 20, "r")
    write(image, "°F" if fahrenheit else "°C", 106, 128, 20)
    leader(image, [(66, 140), (66, 190)])
    caption(image, "SOOT (CALC.)", 684, 62, 20, "r")
    write(image, "G", 670, 104, 20)
    leader(image, [(556, 72), (500, 72), (446, 136)])
    caption(image, "PRESSURE DROP", 446, 360, 20, "r")
    write(image, "MBAR", 548, 362, 20)
    return flat(image, 48)
