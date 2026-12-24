# SPDX-License-Identifier: GPL-3.0-only
# the exhaust dial around the face of the filter, whose channels light up from the middle with the soot
import math

from PIL import Image, ImageChops, ImageDraw, ImageFilter

from dial import Dial
from draw import SCALE
from slanted import FINE, LIGHT, caption, cool, flat, hairline, mix, stripes, write
from words import FIRE

AMBER = (255, 176, 70)
TOP_C, HOT_C = 800, 450  # the end of the dial, and what a regeneration needs


def by_heat(place):
    hot = HOT_C / TOP_C
    return cool(place / hot) if place < hot else mix(AMBER, FIRE, (place - hot) / (1 - hot))


DIAL = Dial(340, color=by_heat)
CENTER = 172, 194
RADIUS, CELLS, ROOM, LEVELS = 104, 17, 12, 20  # of the face, and the room for its light


def at_center(size):
    return CENTER[0] - size // 2, CENTER[1] - size // 2


# every channel of the face: its box, its way from the middle and whether it is open at this end
def channels():
    pitch = 2 * (RADIUS - 5) / CELLS
    for i in range(CELLS):
        for j in range(CELLS):
            x, y = (i - CELLS / 2 + .5) * pitch, (j - CELLS / 2 + .5) * pitch
            if math.hypot(x, y) <= RADIUS - 10:
                box = [(RADIUS + ROOM + at) * FINE for at in (x-pitch*.39, y-pitch*.39, x+pitch*.39, y+pitch*.39)]
                yield box, math.hypot(x, y), (i + j) % 2 == 0


def large():
    return Image.new("RGBA", (2 * (RADIUS + ROOM) * FINE,) * 2)


def reduced(image):
    return image.resize((2 * (RADIUS + ROOM),) * 2, Image.Resampling.LANCZOS)


def face():
    image = large()
    draw, middle = ImageDraw.Draw(image), (RADIUS + ROOM) * FINE
    for radius, fill in ((RADIUS, (52, 56, 64)), (RADIUS - 2.5, (30, 33, 39))):
        draw.ellipse([middle - radius * FINE] * 2 + [middle + radius * FINE - 1] * 2, fill=(*fill, 255))
    for box, _, is_open in channels():
        draw.rectangle(box, fill=(9, 10, 13, 255) if is_open else (58, 62, 70, 255))
    rim = (RADIUS - 1) * FINE
    draw.ellipse([middle - rim] * 2 + [middle + rim] * 2, outline=(128, 136, 150, 255), width=6)
    return reduced(image)


def light(level, near, far):
    image, reach = large(), math.sqrt(level / LEVELS) * (RADIUS - 9)
    for box, way, is_open in channels():
        if is_open and way < reach:
            ImageDraw.Draw(image).rectangle(box, fill=(*mix(near, far, min(1, way / reach)), 255))
    image = reduced(image)
    glow = Image.new("RGBA", image.size, (*far, 0))
    glow.putalpha(ImageChops.lighter(*(image.getchannel("A").filter(ImageFilter.GaussianBlur(radius)).point(
        lambda v, share=share: v * share) for radius, share in ((3, .55), (9, .50)))))
    return flat(Image.alpha_composite(glow, image), 48)


# no soot, then the levels in blue and again in orange
def lights():
    yield Image.new("RGBA", (2 * (RADIUS + ROOM),) * 2)
    for near, far in ((LIGHT, (24, 96, 230)), (AMBER, (255, 88, 10))):
        yield from (light(level, near, far) for level in range(1, LEVELS + 1))


def backdrop(fahrenheit):
    image = Image.new("RGBA", (690, 374))
    image.alpha_composite(DIAL.ring(), at_center(DIAL.size))
    for i in range(5):
        text = str(i * 360 + 32 if fahrenheit else i * 200)
        angle = math.radians(225 - 270 * i / 4)
        x, y = CENTER[0] + 116 * math.cos(angle), CENTER[1] - 121 * math.sin(angle)
        write(image, text, round(x), round(y + 5), 14, SCALE, anchor="m")
    image.alpha_composite(face(), at_center(2 * (RADIUS + ROOM)))
    caption(image, "EXHAUST", CENTER[0], 342, 17, "m")
    write(image, "°F" if fahrenheit else "°C", 198, 370, 17)
    stripes(image, 402, 10)
    caption(image, "SOOT (CALC.)", 388, 118, 21)
    write(image, "G", 652, 196, 30)
    hairline(image, 378, 226, 686, 226, 60)
    caption(image, "PRESSURE DROP", 378, 268, 20)
    write(image, "MBAR", 626, 326, 22)
    return flat(image, 72)
