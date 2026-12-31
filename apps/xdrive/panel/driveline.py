# SPDX-License-Identifier: GPL-3.0-only
# blue light along the shafts and axles of the car renders that the NBT itself holds
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

CARS = json.loads((Path(__file__).resolve().parents[3] / "manager/src/nbt/cars.json").read_text(encoding="utf-8"))

SIZE = (554, 312)  # the render's size, so the light lies exactly over it
FINE = 4  # drawn larger and scaled down, for smooth edges
BLUE = (40, 150, 255)
CORE = (170, 222, 255)
# In the render's pixels. An axle runs from the near hub to the far brake disc, so both follow the car's width.
# The rear shaft lies on the visible one, and the front shaft carries on from it as one line with no visible joint.
TRANSFER_CASE, REAR_DIFF, FRONT_DIFF = (290, 181), (431, 130), (202, 222)
REAR_AXLE, FRONT_AXLE = ((480, 156), (381, 105)), ((260, 252), (161, 201))
# the lit lines, and the differentials with their radius
REAR = (((TRANSFER_CASE, REAR_DIFF), REAR_AXLE), ((*REAR_DIFF, 6),))
FRONT = (((REAR_DIFF, TRANSFER_CASE, FRONT_DIFF), FRONT_AXLE), ((*FRONT_DIFF, 6),))


def mask(parts, width, blur, core, size):
    image = Image.new("L", (size[0] * FINE, size[1] * FINE))
    draw = ImageDraw.Draw(image)
    for lines, joints in parts:
        for line in lines:
            draw.line([(x * FINE, y * FINE) for x, y in line], 255, round(width * FINE), "curve")
        for x, y, r in () if core else joints:
            draw.ellipse([v * FINE for v in (x - r, y - r, x + r, y + r)], 255)
    return image.resize(size, Image.Resampling.BOX).filter(ImageFilter.GaussianBlur(blur))


def layer(parts, color, width, blur, strength, core, size):
    alpha = mask(parts, width, blur, core, size).point(lambda v: min(255, round(v * strength)))
    image = Image.new("RGBA", size, color)
    image.putalpha(alpha)
    return image


# a point of the first car's picture, carried over by the two wheel hubs
def moved(car, point):
    first = CARS[0]
    start, front = complex(*first["front"]), complex(*car["front"])
    turn = (complex(*car["rear"]) - front) / (complex(*first["rear"]) - start)
    spot = front + turn * (complex(*point) - start)
    return spot.real, spot.imag


def placed(part, car):
    lines, joints = part
    return (tuple(tuple(moved(car, p) for p in line) for line in lines),
            tuple((*moved(car, (x, y)), r) for x, y, r in joints))


# a wide soft halo, the lit part, and a thin light core along the shafts only
def light(front, car):
    parts = [placed(part, car) for part in ([REAR, FRONT] if front else [REAR])]
    size = (SIZE[0], car["height"])
    image = Image.new("RGBA", size)
    for color, width, blur, strength, core in ((BLUE, 22, 12, 0.6, False), (BLUE, 6, 2, 0.9, False),
                                                (CORE, 1.8, 0.6, 0.8, True)):
        image.alpha_composite(layer(parts, color, width, blur, strength, core, size))
    return image


# per car: no light, the rear axle alone, and both axles with the transfer case
def lights(car):
    return [Image.new("RGBA", (SIZE[0], car["height"])), light(False, car), light(True, car)]
