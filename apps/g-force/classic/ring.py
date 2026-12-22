# SPDX-License-Identifier: GPL-3.0-only
# the gauge's ring closed to a circle: its segments glow towards the pull and a red point shows its strength.
# Six arcs change on their own; pull.hpp picks their states and the point's place.
import math

from PIL import Image, ImageDraw, ImageFilter, ImageFont

from classic_gauge import FINE, HOT, RED, lit, unlit
from slanted import flat

SIZE, CENTER, RIM = 324, 162, 152
OUTER, MIDDLE, INNER = 144, 132, 119
FULL, HALF = 90, 45  # the circles of 1 g and half of it; the point stops at 1.2 g
SEGMENTS, ARC, REACH = 24, 4, 52  # segments, those of one arc, and how many degrees from the pull they glow
POINT, STEP, TILE = 40, 3, 17  # the point with its glow, one of its steps, and the steps inside a tile


def polar():
    for y in range(SIZE * FINE):
        for x in range(SIZE * FINE):
            dx, dy = x + .5 - CENTER * FINE, CENTER * FINE - y - .5
            radius = math.hypot(dx, dy) / FINE
            if INNER <= radius <= RIM + 8:
                yield x, y, radius, math.degrees(math.atan2(dy, dx)) % 360


def rim(radius, angle):
    off = abs(radius - RIM)
    top = .5 + .5 * math.cos(math.radians(angle - 105))
    shine = .16 + .84 * top ** 3 if off < .8 else (.16 + .84 * top ** 3) * .42 * math.exp(-(off - .8) / 2.6)
    return 0 if radius < RIM - 2.5 else 118 * shine


def on_segment(radius, angle):
    arc = math.radians(1) * radius
    near, quarter = (min(angle % turn, turn - angle % turn) * arc for turn in (360 / SEGMENTS, 90))
    return radius <= OUTER and near >= .75 and quarter >= 4.4 * max(0, (radius - MIDDLE) / (OUTER - MIDDLE))


class Ring:
    def __init__(self):
        size = (SIZE * FINE,) * 2
        self.dark, self.glow = Image.new("RGBA", size), Image.new("RGBA", size)
        dark, glow = self.dark.load(), self.glow.load()
        for x, y, radius, angle in polar():
            if on_segment(radius, angle):
                # the shades of a gauge's segment, spread over this ring's width
                as_gauge = 104 + (radius - INNER) / (OUTER - INNER) * 22
                dark[x, y], glow[x, y] = (*unlit(as_gauge), 255), (*lit(as_gauge), 255)
            elif radius > OUTER + 1:
                dark[x, y] = (255, 255, 255, round(rim(radius, angle)))

    @staticmethod
    def reduced(image):
        return image.resize([side // FINE for side in image.size], Image.Resampling.LANCZOS)

    def scale(self):
        image, middle = self.dark.copy(), CENTER * FINE
        draw = ImageDraw.Draw(image)
        for radius, alpha in ((FULL, 58), (HALF, 46)):
            draw.ellipse([middle - radius * FINE] * 2 + [middle + radius * FINE] * 2, outline=(255, 255, 255, alpha), width=4)
        for ends in ((-104, 0, 104, 0), (0, -104, 0, 104)):
            draw.line([middle + end * FINE for end in ends], (255, 255, 255, 46), 4)
        image = self.reduced(image)
        for text, y in (("0.5", HALF - 13), ("1", FULL - 13)):
            ImageDraw.Draw(image).text((CENTER + 9, CENTER + y), text, (150, 150, 150), ImageFont.load_default(20), "lm")
        return image

    def segment(self, i):
        mask = Image.new("L", self.glow.size)
        ends = (-(i + 1) * 360 / SEGMENTS, -i * 360 / SEGMENTS)
        ImageDraw.Draw(mask).pieslice([0, 0, *self.glow.size], *ends, 255)
        return self.reduced(Image.composite(self.glow, Image.new("RGBA", self.glow.size), mask))

    def box(self, arc):
        angles = [math.radians((arc * ARC + part / 4) * 360 / SEGMENTS) for part in range(ARC * 4 + 1)]
        spots = [(CENTER + r * math.cos(a), CENTER - r * math.sin(a)) for a in angles for r in (INNER, OUTER)]
        low, high = ([pick(axis) for axis in zip(*spots)] for pick in (min, max))
        return *(int(side) - 1 for side in low), *(int(side) + 2 for side in high)

    # per arc: dark, then the pull from nine half segments before its middle to nine after it
    def states(self):
        for arc in range(SEGMENTS // ARC):
            box = self.box(arc)
            segments = [self.segment(arc * ARC + i).crop(box) for i in range(ARC)]
            yield Image.new("RGBA", segments[0].size)
            for pull in range(-9, 10):
                image = Image.new("RGBA", segments[0].size)
                for i, segment in enumerate(segments):
                    away = abs(pull - (2 * i - ARC + 1)) * 180 / SEGMENTS
                    share = min(1, max(0, 1 - away / REACH) * 1.7)
                    segment = segment.copy()
                    segment.putalpha(segment.getchannel("A").point(lambda alpha: round(alpha * share)))
                    image.alpha_composite(segment)
                yield flat(image, 24)


# a tile without the point, then with it on each of the tile's places
def points():
    size, middle = POINT * FINE, POINT * FINE / 2
    glow = Image.new("RGBA", (size, size), (*RED, 0))
    draw = ImageDraw.Draw(alpha := Image.new("L", (size, size)))
    draw.ellipse([middle - 12 * FINE] * 2 + [middle + 12 * FINE] * 2, fill=170)
    glow.putalpha(alpha.filter(ImageFilter.GaussianBlur(3.4 * FINE)))
    draw = ImageDraw.Draw(glow)
    draw.ellipse([middle - 8.5 * FINE] * 2 + [middle + 8.5 * FINE] * 2, fill=(*RED, 255))
    draw.ellipse([middle - 3.6 * FINE, middle - 4.4 * FINE, middle + 3.2 * FINE, middle + 2.2 * FINE], fill=(*HOT, 255))
    point = flat(glow.resize((POINT, POINT), Image.Resampling.LANCZOS), 20)
    side = (TILE - 1) * STEP + POINT
    yield Image.new("RGBA", (side, side))
    for y in range(TILE):
        for x in range(TILE):
            image = Image.new("RGBA", (side, side))
            image.paste(point, (x * STEP, y * STEP))
            yield image
