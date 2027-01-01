# SPDX-License-Identifier: GPL-3.0-only
# what the drawn styles have in common: the temperatures on the right and the performance values along the foot
from pathlib import Path
import re

from PIL import Image

from draw import SCALE
from looks import RED_RPM
from slanted import RED, hairline

LEFT = 690  # the temperatures begin here, where iDrive's split screen does
SCALES = Path(__file__).resolve().parents[1] / "scales.inc"
TEMPERATURES = re.findall(r'SCALE\(\w+, "([^"]+)", (\d+), (\d+), (\d+)\)', SCALES.read_text(encoding="utf-8"))
assert len(TEMPERATURES) == 3

HEAT = 257, 14  # size of a temperature's bar
HEAT_LEFT, HEAT_RIGHT, FIRST, PITCH = 758, 990, 72, 116
STRIP = 256  # the performance values begin here
RPM, TORQUE = 10, 360  # left ends of both bars
POWER = 320, 18  # their size
BASELINE, BAR_TOP, FOOT = 304, 314, 350
RPM_RIGHT, SPEED_RIGHT, TORQUE_RIGHT = 114, 292, 474
RPM_END, NM_END, LB_FT = 8000, 700, .737562


# each number under its place from 0 to 1, kept inside the bar
def scale(look, image, marks, left, width, baseline, size=14, red=None):
    for text, place in marks:
        anchor = "l" if place < .02 else "r" if place > .98 else "m"
        hot = red is not None and place >= red
        look.text(image, text, left + width * place, baseline, size, anchor, RED if hot else SCALE, .6)


def column(look, fahrenheit):
    image = Image.new("RGBA", (1024 - LEFT, 374))
    hairline(image, 728 - LEFT, 14, 728 - LEFT, 360, 90)
    for i, (name, *ends) in enumerate(TEMPERATURES):
        y = FIRST + PITCH * i
        look.text(image, name, HEAT_LEFT - LEFT, y, 18)
        look.text(image, "°F" if fahrenheit else "°C", HEAT_RIGHT + 6 - LEFT, y + 3, 20)
        ends = [str(round(int(end) * 1.8 + 32)) if fahrenheit else end for end in ends]
        image.alpha_composite(look.track(*HEAT), (HEAT_LEFT - LEFT, y + 15))
        scale(look, image, zip(ends, (0, .5, 1)), HEAT_LEFT - LEFT, HEAT[0], y + 44, red=1)
    return image


def torque_marks(pound_feet):
    if not pound_feet:
        return [(str(nm), nm / NM_END) for nm in range(0, NM_END + 1, 175)]
    return [(str(value), value / (NM_END * LB_FT)) for value in range(0, 501, 100)]


# In pound-feet the bar keeps its Nm range and the numbers stand where their values fall.
def performance(look, miles, pound_feet):
    image = Image.new("RGBA", (LEFT, 374))
    hairline(image, 6, 258, 684, 258, 70)
    image.alpha_composite(look.track(*POWER, RED_RPM), (RPM, BAR_TOP))
    image.alpha_composite(look.track(*POWER), (TORQUE, BAR_TOP))
    look.text(image, "RPM", RPM_RIGHT + 8, BASELINE, 16)
    look.text(image, "MPH" if miles else "KM/H", SPEED_RIGHT + 8, BASELINE, 16)
    look.text(image, "LB-FT" if pound_feet else "NM", TORQUE_RIGHT + 8, BASELINE, 16)
    thousands = [(str(i), i * 1000 / RPM_END) for i in range(RPM_END // 1000 + 1)]
    scale(look, image, thousands, RPM, POWER[0], FOOT, red=.75)
    scale(look, image, torque_marks(pound_feet), TORQUE, POWER[0], FOOT)
    return image.crop((0, STRIP, LEFT, 374))
