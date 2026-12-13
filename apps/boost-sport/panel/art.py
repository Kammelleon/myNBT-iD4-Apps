# SPDX-License-Identifier: GPL-3.0-only
# rasterize the Boost captions and scale labels
from PIL import Image

from draw import frame, font, label, spread, RED, SCALE

RPM_LIMITS = (6000, 7000, 8000, 9000)
NM_STEPS = {500: 100, 600: 150, 640: 160, 700: 175, 750: 150, 800: 200, 900: 150, 1000: 200}


# each number sits under its own value on the bar, which is 678 wide and starts 4 left of the image
def scale_labels(limit, rpm):
    image = Image.new("RGBA", (712, 22))
    step = 1000 if rpm else NM_STEPS[limit]
    values = range(0, limit+1, step)
    face = font(15)
    for value in values:
        text = str(value // 1000 if rpm else value)
        width = face.getlength(text) + len(text) - 1
        x = max(0, value * 678 / limit - 4 - width / 2)
        last = value == values[-1]
        label(image, text, x, 16, 15, 1, RED if rpm and last else SCALE)
    tail = "×1000" if rpm else "NM"
    label(image, tail, x + width + 3, 16, 12, 0, RED if rpm else SCALE)
    return image


def background():
    image = frame()
    label(image, "KM/H", 646, 117, 20, 2)
    for name, y, red in (("COOLANT", 73, "117"), ("OIL", 259, "150")):
        label(image, name, 763, y, 18, 3)
        label(image, "°C", 1005, y, 20)
        spread(image, ["40", "90", red], 763, 1020, y+52, 14, 0)
    return image
