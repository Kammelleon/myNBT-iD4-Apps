# SPDX-License-Identifier: GPL-3.0-only
# force readings, directional peaks and driver controls

from PIL import Image

from band import Band
from dial import DARK
from draw import WHITE
from ring import Compass
from slanted import LIGHT, MARGIN, RED, caption, cell, flat, hairline, m_color, numerals, stripes, write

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
