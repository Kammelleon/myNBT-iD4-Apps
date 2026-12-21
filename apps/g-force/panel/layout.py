# SPDX-License-Identifier: GPL-3.0-only
# G-Force readings, directional peaks and driver controls
from pathlib import Path

from PIL import Image

from band import Band
from dial import DARK
from draw import WHITE
from ring import Compass, dots
from slanted import LIGHT, MARGIN, RED, caption, cell, flat, hairline, m_color, numerals, stripes, write
from sport_panel import Panel as SportPanel

RING = Compass()


def backdrop(controls_only):
    image = Image.new("RGBA", (1024, 374))
    image.alpha_composite(RING.scale(), (2, 18))
    caption(image, "1.2 G", 304, 30, 15)
    stripes(image, 372, 18)
    for y, title in ((74, "LATERAL"), (194, "LONGITUDINAL")):
        caption(image, title, 372, y, 22)
        caption(image, "G", 532, y+70, 26)
    caption(image, "PEAK", 372, 316, 18)
    for i, title in enumerate("LRAB"):
        caption(image, title, 372 + 80*i, 356, 18)
    if controls_only:
        hairline(image, 742, 20, 720, 350)
        for y, title in ((90, "THROTTLE"), (200, "STEERING"), (306, "BRAKE")):
            caption(image, title, 764, y, 22)
        write(image, "%", 976, 90, 26)
        write(image, "°", 976, 200, 26)
        return flat(image.crop((700, 0, 1024, 374)), 128)
    return flat(image.crop((0, 0, 690, 374)), 128)


def controls(steering):
    band = Band(250, 13, sectors=5)
    for step in range(-15 if steering else 0, 16 if steering else 31):
        colors = []
        for i in range(30):
            distance = (14-i if step < 0 else i-15) if steering else i
            color = DARK
            if 0 <= distance < abs(step):
                color = WHITE if distance == abs(step)-1 else m_color(distance / (14 if steering else 29))
            colors.append((i, color))
        yield flat(band.drawn(colors), 32)


def labels():
    for text, color in (("−", WHITE), ("OFF", WHITE), ("ON", RED)):
        image = Image.new("RGBA", (100, 50))
        write(image, text, 92, 45, 56, color, "Bold", anchor="r")
        yield flat(image)
    for text in ("", "L", "R"):
        image = Image.new("RGBA", (26, 28))
        caption(image, text, 4, 23, 22, color=LIGHT)
        yield flat(image)


def decimals(size, color=WHITE):
    yield from numerals(size, color)
    for i in ("0.", "1.", "2.", ""):
        image = Image.new("RGBA", (cell(size)*3//2 + 2*MARGIN, round(size * .82)))
        write(image, i, image.width/2 - size*.055, image.height-4, size, color, "Bold", anchor="m")
        yield flat(image)


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add(55000, [backdrop(False), backdrop(True)])
        self.add(55002, RING.states())
        self.add(55164, dots())
        self.add(55606, decimals(84))
        self.add(55622, decimals(28))
        self.add(55638, decimals(28, RED))
        self.add(55654, numerals(56))
        self.add(55666, controls(False))
        self.add(55697, controls(True))
        self.add(55728, labels())
        self.place(200, 55000, 0, 0)
        self.move([200], 0, 0)
        self.place(201, 55001, 700, 0)
        for sector in range(6):
            x, y = RING.bounds(sector)[:2]
            self.place(202+sector, 55002+sector*27, x+2, y+18)
        model = 208
        for y in range(-2, 3):
            for x in range(-2, 3):
                if abs(x)+abs(y) < 4:
                    self.place(model, 55164, 126+63*x, 142+63*y)
                    model += 1
        self.readings()
        self.move(range(202, 247), 0, 0)
        return self.save(target)

    def readings(self):
        for i in range(6):
            base, size = (55606, 84) if i < 2 else (55622, 28)
            x, y = (372, 144+120*i) if i < 2 else (390+80*(i-2), 356)
            for j, offset in enumerate((0, 1.5, 2.5)):
                left = x + round(offset*cell(size)) - MARGIN
                self.place(229+3*i+j, base+(15, 10, 11)[j], left, y-self.images[base].height+4)
        for i in range(6):
            self.place(247+i, 55665 if i % 3 else 55664, 960-(1+i%3)*cell(56), 48+110*(i//3))
        self.place(253, 55666, 756, 108)
        self.place(254, 55712, 756, 218)
        self.place(255, 55728, 874, 261)
        self.place(256, 55731, 986, 177)
