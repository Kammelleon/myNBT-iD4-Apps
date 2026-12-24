# SPDX-License-Identifier: GPL-3.0-only
# the filter in section and the glow that fills its channels from the outlet: blue soot, orange while it burns.
# The glow is cut into slices that change on their own; bars.hpp and classic.hpp choose their states.
from pathlib import Path

from PIL import Image, ImageChops, ImageFilter

from slanted import flat, mix

HERE = Path(__file__).resolve().parent
SLICES, STEPS = 6, 4
COUNT = SLICES * STEPS
COOL, HOT = ((132, 200, 255), (24, 104, 236)), ((255, 206, 120), (255, 92, 8))  # at the front of the glow and behind it
FRONT, SOFT = .10, .012  # of the filter's length
BLOOM = ((2, .50), (5, .36), (10, .24))


def picture(name, mode, width):
    image = Image.open(HERE / name).convert(mode)
    if width in (None, image.width):
        return image
    image = image.resize((width, round(image.height * width / image.width)), Image.Resampling.LANCZOS)
    return flat(image, 128) if mode == "RGBA" else image


def table(function):
    return [max(0, min(255, round(function(i / 255)))) for i in range(256)]


class Cutaway:
    def __init__(self, width=None):
        self.picture = picture("filter.png", "RGBA", width)
        self.place, self.glow = picture("glow.png", "LA", width).split()

    # where slice i lies, with room for the light around it
    def box(self, i):
        lit = self.between(1 - (i+1) / SLICES, 1 - i / SLICES).getbbox()
        width, height = self.picture.size
        return max(0, lit[0]-14), max(0, lit[1]-12), min(width, lit[2]+14), min(height, lit[3]+12)

    def between(self, low, high):
        def inside(x):
            return 255 * min(1, max(0, (x-low) / SOFT + .5)) * min(1, max(0, (high-x) / SOFT + .5)) if x else 0
        return ImageChops.multiply(self.place.point(table(inside)), self.glow.point(lambda v: min(255, v * 4)))

    # the light of the channels from low to high; a front is brighter at its low end
    def light(self, low, high, colours, front):
        def channel(k):
            def colour(x):
                near = max(0, 1 - (x-low) / FRONT) if front else 0
                return mix(colours[1], colours[0], near ** 1.3)[k]
            return self.place.point(table(colour))
        cover = self.between(low, high)
        bright = Image.merge("RGB", [ImageChops.multiply(channel(k), self.glow) for k in range(3)])
        lit = Image.composite(bright, Image.new("RGB", bright.size), cover)
        total = lit
        for radius, share in BLOOM:
            total = ImageChops.screen(total, lit.filter(ImageFilter.GaussianBlur(radius)).point(lambda v: v * share))
        # light without a surface: its strength becomes the opacity
        red, green, blue = total.split()
        strength = ImageChops.lighter(ImageChops.lighter(red, green), blue)
        pixels = [(r * 255 // a, g * 255 // a, b * 255 // a) if a else (0, 0, 0)
                  for r, g, b, a in zip(red.getdata(), green.getdata(), blue.getdata(), strength.getdata())]
        colour = Image.new("RGB", total.size)
        colour.putdata(pixels)
        colour.putalpha(ImageChops.lighter(strength, cover.point(lambda v: v * 9 // 10)))
        return colour

    # per slice: dark, the front on each of its steps, all lit with the front further on and no seam before the next
    def states(self, colours):
        for i in range(SLICES):
            box, high = self.box(i), 1 - i / SLICES
            yield Image.new("RGBA", (box[2]-box[0], box[3]-box[1]))
            for step in range(1, STEPS + 2):
                low = high - min(step, STEPS) / COUNT - (SOFT if step > STEPS else 0)
                yield flat(self.light(low, high, colours, step <= STEPS).crop(box), 56 if step <= STEPS else 24)
