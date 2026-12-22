# SPDX-License-Identifier: GPL-3.0-only
# the circular force scale, six independent arcs and the dot shared by overlapping tiles
from PIL import Image, ImageDraw

from dial import DARK, START, Dial
from draw import WHITE
from slanted import FINE, LIGHT, flat, m_color


class Compass(Dial):
    def __init__(self):
        super().__init__(340, sectors=12)
        self.step = 360 / self.count
        self.inner = self.outer * .91

    def blade(self, i):
        # center blade zero on the right, with positive angles towards the top
        return super().blade((START - (2.6 + self.step*.66)/2) / self.step - i)

    def scale(self):
        image = self.large()
        draw = ImageDraw.Draw(image)
        for radius, alpha in ((168, 46), (141, 26), (110, 60), (55, 60)):
            bounds = [FINE * (self.center + delta) for delta in (-radius, radius)]
            draw.ellipse([bounds[0]]*2 + [bounds[1]]*2, outline=(255, 255, 255, alpha), width=5)
        for angle in range(0, 360, 90):
            draw.line([self.at(10, angle), self.at(141, angle)], (255, 255, 255, 50), FINE)
        for i in range(self.count):
            draw.polygon(self.blade(i), DARK)
        return self.reduced(image)

    def bounds(self, sector):
        points = [p for i in range(12*sector, 12*sector+12) for p in self.blade(i)]
        low = [int(min(axis) / FINE) - 3 for axis in zip(*points)]
        high = [int(max(axis) / FINE) + 4 for axis in zip(*points)]
        return *low, *high

    def states(self):
        for sector in range(6):
            box = self.bounds(sector)
            for head in range(-8, 19):
                image = self.large()
                for i in range(12):
                    distance = abs(i - head)
                    if distance <= 7:
                        color = m_color(.9 * distance / 7) if distance else WHITE
                        ImageDraw.Draw(image).polygon(self.blade(12*sector+i), color)
                yield flat(self.reduced(image).crop(box), 16)


def dots():
    dot = Image.new("RGBA", (32, 32))
    for inset, alpha in enumerate((16, 32, 54, 80, 105, 127, 145)):
        ImageDraw.Draw(dot).ellipse((inset, inset, 31-inset, 31-inset), (*LIGHT, alpha))
    core = Image.new("RGBA", (32 * FINE,) * 2)
    ImageDraw.Draw(core).ellipse((28, 28, 99, 99), WHITE)
    dot.alpha_composite(core.resize(dot.size, Image.Resampling.BOX))
    dot = flat(dot, 12)
    yield Image.new("RGBA", (92, 92))
    for y in range(21):
        for x in range(21):
            image = Image.new("RGBA", (92, 92))
            image.paste(dot, (x * 3, y * 3))
            yield image
