# SPDX-License-Identifier: GPL-3.0-only
# blue light along the shafts and axles of the F10 render that the NBT itself holds
from PIL import Image, ImageDraw, ImageFilter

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


def mask(parts, width, blur, core):
    image = Image.new("L", (SIZE[0] * FINE, SIZE[1] * FINE))
    draw = ImageDraw.Draw(image)
    for lines, joints in parts:
        for line in lines:
            draw.line([(x * FINE, y * FINE) for x, y in line], 255, round(width * FINE), "curve")
        for x, y, r in () if core else joints:
            draw.ellipse([v * FINE for v in (x - r, y - r, x + r, y + r)], 255)
    return image.resize(SIZE, Image.Resampling.BOX).filter(ImageFilter.GaussianBlur(blur))


def layer(parts, color, width, blur, strength, core=False):
    alpha = mask(parts, width, blur, core).point(lambda v: min(255, round(v * strength)))
    image = Image.new("RGBA", SIZE, color)
    image.putalpha(alpha)
    return image


# a wide soft halo, the lit part, and a thin light core along the shafts only
def light(front):
    parts = [REAR, FRONT] if front else [REAR]
    image = Image.new("RGBA", SIZE)
    for color, width, blur, strength, core in ((BLUE, 22, 12, 0.6, False), (BLUE, 6, 2, 0.9, False),
                                                (CORE, 1.8, 0.6, 0.8, True)):
        image.alpha_composite(layer(parts, color, width, blur, strength, core))
    return image


# no light, the rear axle alone, and both axles with the transfer case
def lights():
    return [Image.new("RGBA", SIZE), light(False), light(True)]
