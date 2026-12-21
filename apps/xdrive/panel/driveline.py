# SPDX-License-Identifier: GPL-3.0-only
# blue light along the shafts and axles of the F11 render that the NBT itself holds
from PIL import Image, ImageDraw, ImageFilter

SIZE = (554, 312)  # the render's size, so the light lies exactly over it
BLUE = (40, 150, 255)
CORE = (170, 222, 255)
# lines and joints in the render's pixels: rear shaft and rear axle, then front shaft and front axle
REAR = ([((288, 181), (432, 139)), ((482, 161), (402, 119))], [((436, 140), 5)])
FRONT = ([((287, 184), (222, 226)), ((262, 252), (190, 214))], [((220, 227), 5), ((287, 182), 7)])


def mask(parts, width, blur, joints=True):
    image = Image.new("L", SIZE)
    draw = ImageDraw.Draw(image)
    for lines, ends in parts:
        for line in lines:
            draw.line(line, 255, width)
        for (x, y), r in ends if joints else ():
            draw.ellipse((x-r, y-r, x+r, y+r), 255)
    return image.filter(ImageFilter.GaussianBlur(blur))


def layer(parts, color, width, blur, strength, joints=True):
    alpha = mask(parts, width, blur, joints).point(lambda v: min(255, round(v * strength)))
    image = Image.new("RGBA", SIZE, color)
    image.putalpha(alpha)
    return image


# a wide soft halo, the lit part, and a thin light core along the shafts only
def light(front):
    parts = [REAR, FRONT] if front else [REAR]
    image = Image.new("RGBA", SIZE)
    for color, width, blur, strength, joints in ((BLUE, 26, 14, 0.75, True), (BLUE, 7, 2.5, 0.85, True),
                                                  (CORE, 2, 0.7, 0.7, False)):
        image.alpha_composite(layer(parts, color, width, blur, strength, joints))
    return image


# no light, the rear axle alone, and both axles with the transfer case
def lights():
    return [Image.new("RGBA", SIZE), light(False), light(True)]
