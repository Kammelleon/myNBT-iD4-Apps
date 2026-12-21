# SPDX-License-Identifier: GPL-3.0-only
# the parts of the Performance page that do not move: dial rings, captions, units and scale numbers
from PIL import Image

from dial import Dial
from slanted import caption, flat, hairline, stripes, write

RPM_LIMITS = (6000, 7000, 8000, 9000)
NM_STEPS = {500: 100, 600: 100, 640: 80, 700: 100, 750: 150, 800: 100, 900: 100, 1000: 200}
LB_FT = 0.737562
# speed and temperature units of the backdrops, in page/models.hpp order
LOOKS = (("KM/H", "°C"), ("MPH", "°C"), ("KM/H", "°F"), ("MPH", "°F"))

SIZE, TOP = 320, 26
# the engine speed turns red over its last eighth, on the scale to 8000 from 7000 on
RPM_DIAL, NM_DIAL = Dial(SIZE, red=42), Dial(SIZE)
# where the dials, the road speed and the temperatures stand: full page and beside the split screen
FULL = {"dials": (2, 700), "speed": (511, 164, 196), "coolant": (430, 318), "oil": (580, 318), "above": 52}
SPLIT = {"dials": (0, 368), "speed": (344, 336, 362), "coolant": (150, 342), "oil": (518, 342), "above": 48}


def backdrop(width, spots, speed, temperature):
    image = Image.new("RGBA", (width, 374))
    for x, dial in zip(spots["dials"], (RPM_DIAL, NM_DIAL)):
        image.alpha_composite(dial.ring(), (x, TOP))
    caption(image, "RPM", spots["dials"][0] + SIZE/2, 238, anchor="m")
    x, _, below = spots["speed"]
    caption(image, speed, x, below, 22 if width == 1024 else 19, "m")
    for name in ("coolant", "oil"):
        x, baseline = spots[name]
        caption(image, name.upper(), x+10, baseline - spots["above"], 18, "m")
        write(image, temperature, x+43, baseline, 24)
    if width == 1024:
        stripes(image, 462, 24)
        hairline(image, 370, 226, 652, 226)
        hairline(image, 519, 244, 503, 344)
    return flat(image, 128)


def rpm_numbers(limit):
    last = limit // 1000
    return RPM_DIAL.numbers([(str(i), i / last) for i in range(last+1)])


# in pound-feet the ring keeps its Nm limit and the numbers stand where their lb-ft values fall
def torque_numbers(limit, pound_feet=False):
    end, step = (limit * LB_FT, 100) if pound_feet else (limit, NM_STEPS[limit])
    return NM_DIAL.numbers([(str(value), value / end) for value in range(0, int(end)+1, step)])


def torque_caption(text):
    image = Image.new("RGBA", (90, 28))
    caption(image, text, 45, 22, anchor="m")
    return flat(image)
