# SPDX-License-Identifier: GPL-3.0-only
# a gauge in the manner of the head unit's own sport displays: grey segments that light up to a red pointer. The lit part
# is cut into sectors that change on their own; the states match gauge.hpp.
import math

from PIL import Image, ImageChops, ImageDraw, ImageFilter

from slanted import flat, mix

FINE = 3
SECTORS, STEPS = 8, 6  # steps of a sector, as many as the blades of a dial's sector
COUNT = SECTORS * STEPS
START, SWEEP, SEGMENT = 210, 240, 15  # degrees; the scale runs clockwise
WIDTH, HEIGHT, CENTER = 304, 284, 152
RIM, OUTER, MIDDLE, INNER, HUB, TIP = 133.5, 126, 115.5, 104, 78, 146
SHADE = 62  # degrees of the soft shade behind the end of the scale
RED, HOT = (255, 40, 30), (255, 214, 206)


def segment(radius, travel):
    """whether a pixel belongs to a segment: thin gaps between them and a dark wedge at every quarter"""
    if not (INNER <= radius <= OUTER and travel <= SWEEP):
        return False
    arc = math.radians(1) * radius
    near = min(travel % SEGMENT, SEGMENT - travel % SEGMENT) * arc
    quarter = min(abs(travel - mark) for mark in (60, 120, 180)) * arc
    return near >= .75 and quarter >= 4.4 * max(0, (radius - MIDDLE) / (OUTER - MIDDLE))


def unlit(radius):
    if radius >= MIDDLE:
        return mix((44, 45, 48), (55, 56, 60), (radius - MIDDLE) / (OUTER - MIDDLE))
    return mix((24, 24, 26), (33, 34, 36), (radius - INNER) / (MIDDLE - INNER))


def lit(radius):
    t = (radius - INNER) / (OUTER - INNER)
    return mix((112, 26, 5), (196, 58, 14), t ** 1.4) if radius >= MIDDLE else mix((46, 8, 2), (104, 23, 5), min(1, t * 1.8))


def rim(radius, travel):
    """the bright line around the scale, lit from above"""
    off = abs(radius - RIM)
    if radius < RIM - 2.5 or off > 8:
        return 0
    top = .5 + .5 * math.cos(math.radians(START - travel - 105))
    return 118 * (.16 + .84 * top ** 3) * (1 if off < .8 else .42 * math.exp((.8 - off) / 2.6))


class Gauge:
    # a gauge at full size, or smaller for the split screen; every length below is that of the full size
    def __init__(self, scale=1):
        self.fine = FINE * scale
        self.size = self.width, self.height = round(WIDTH * scale), round(HEIGHT * scale)
        self.center = CENTER * scale
        size = self.width * FINE, self.height * FINE
        self.dark, self.light = Image.new("RGBA", size), Image.new("RGBA", size)
        dark, light = self.dark.load(), self.light.load()
        for x, y, radius, travel in self.polar():
            if segment(radius, travel):
                dark[x, y], light[x, y] = (*unlit(radius), 255), (*lit(radius), 255)
            elif travel <= SWEEP + 3 or travel >= 357:
                dark[x, y] = (255, 255, 255, round(rim(radius, travel)))
            elif travel < SWEEP + SHADE and radius <= OUTER + 3:
                fade = (1 - (travel - SWEEP) / SHADE) * (.45 + .55 * (radius - HUB) / (OUTER - HUB))
                dark[x, y] = (255, 255, 255, round(34 * fade))
        self.line(ImageDraw.Draw(self.dark), SWEEP, OUTER + 2, (40, 0, 0), (232, 8, 6), 1.7)

    def at(self, travel, radius):
        angle, middle = math.radians(START - travel), CENTER * self.fine
        return middle + radius * self.fine * math.cos(angle), middle - radius * self.fine * math.sin(angle)

    def polar(self):
        """every fine pixel of the gauge with its radius and its way along the scale in degrees"""
        middle = CENTER * self.fine
        for y in range(self.height * FINE):
            for x in range(self.width * FINE):
                dx, dy = x + .5 - middle, y + .5 - middle
                radius = math.hypot(dx, dy) / self.fine
                if HUB < radius < RIM + 15:
                    yield x, y, radius, (START + math.degrees(math.atan2(dy, dx))) % 360

    def line(self, draw, travel, end, first, last, width):
        for i in range(40):
            a, b = (HUB + (end - HUB) * k / 40 for k in (i, i + 1))
            colour = (*mix(first, last, min(1, i / 32)), 255)
            draw.line((*self.at(travel, a), *self.at(travel, b)), fill=colour, width=round(width * self.fine))

    def reduced(self, image):
        return image.resize(self.size, Image.Resampling.LANCZOS)

    def scale(self):
        return self.reduced(self.dark)

    def pointer(self, travel):
        image = Image.new("RGBA", self.dark.size)
        draw, spread, at = ImageDraw.Draw(image), math.degrees(8.5 / TIP), self.at
        self.line(draw, travel, OUTER + 4, (60, 2, 0), (255, 44, 30), 2.2)
        draw.polygon([at(travel, 121), at(travel - spread, TIP), at(travel, TIP - 5), at(travel + spread, TIP)], (*RED, 255))
        draw.line((*at(travel, 128), *at(travel, TIP - 6)), (*HOT, 255), round(1.6 * self.fine))
        glow = Image.new("RGBA", image.size, (*RED, 0))
        glow.putalpha(image.getchannel("A").filter(ImageFilter.GaussianBlur(5 * self.fine)))
        return Image.alpha_composite(glow, image)

    def box(self, sector):
        ends = [self.at(SWEEP * (sector + part / 8) / SECTORS, radius) for part in range(9) for radius in (HUB, TIP)]
        low = [max(0, int(min(axis) / FINE) - 11) for axis in zip(*ends)]
        high = [min(limit, int(max(axis) / FINE) + 12) for axis, limit in zip(zip(*ends), self.size)]
        return *low, *high

    def part(self, sector, steps, pointer):
        first, last = (SWEEP * (sector * STEPS + step) / COUNT for step in (0, steps))
        image = Image.new("RGBA", self.dark.size)
        if steps:
            mask = Image.new("L", image.size)
            edge = [(CENTER - TIP) * self.fine] * 2 + [(CENTER + TIP) * self.fine] * 2
            ImageDraw.Draw(mask).pieslice(edge, first - START, last - START, 255)
            image.paste(self.light, (0, 0), ImageChops.multiply(mask, self.light.getchannel("A")))
        if pointer:
            image = Image.alpha_composite(image, self.pointer(last))
        return flat(self.reduced(image).crop(self.box(sector)), 48)

    # per sector: empty, lit up to the pointer on each of its steps, all lit with the pointer further on
    def states(self):
        for sector in range(SECTORS):
            box = self.box(sector)
            yield Image.new("RGBA", (box[2] - box[0], box[3] - box[1]))
            for steps in range(1, STEPS + 1):
                yield self.part(sector, steps, True)
            yield self.part(sector, STEPS, False)

    # a target over the gauge, per sector: nothing, then each of its two segments in red
    def targets(self):
        red = Image.new("RGBA", self.dark.size)
        pixels = red.load()
        for x, y, radius, travel in self.polar():
            if segment(radius, travel):
                pixels[x, y] = (*((232, 34, 47) if radius >= MIDDLE else (180, 22, 36)), 255)
        edge = [(CENTER - TIP) * self.fine] * 2 + [(CENTER + TIP) * self.fine] * 2
        for sector in range(SECTORS):
            box = self.box(sector)
            yield Image.new("RGBA", (box[2] - box[0], box[3] - box[1]))
            for first in (SWEEP * sector / SECTORS, SWEEP * sector / SECTORS + SEGMENT):
                mask = Image.new("L", red.size)
                ImageDraw.Draw(mask).pieslice(edge, first - START, first + SEGMENT - START, 255)
                image = Image.new("RGBA", red.size)
                image.paste(red, (0, 0), ImageChops.multiply(mask, red.getchannel("A")))
                yield flat(self.reduced(image).crop(box), 48)

    # the pointer at the very start of the scale, in the place of the first sector
    def resting(self):
        return self.part(0, 0, True)
