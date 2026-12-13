# SPDX-License-Identifier: GPL-3.0-only
# precompute complete tracks so each level change needs one model call
from PIL import Image, ImageDraw

from art import BLUE, LIGHT, RED, WHITE

OFF = "#1a1f27"


def track(colors, width, height, tilt, gap, red_zone=None):
    count = len(colors)
    pitch = (width - tilt + gap) / count
    image = Image.new("RGBA", (width*4, height*4))
    draw = ImageDraw.Draw(image)
    segments = []
    for i in range(count):
        x = round(i*pitch*4)
        end = round(((i+1)*pitch-gap)*4)-1
        bottom = height*4-1
        points = [(x+4*tilt, 0), (end+4*tilt, 0), (end, bottom), (x, bottom)]
        segments.append(points)
        draw.polygon(points, "#3a1216" if red_zone is not None and i >= red_zone else OFF)
    yield image.resize((width, height), Image.Resampling.BOX)
    for points, color in zip(segments, colors):
        draw.polygon(points, color)
        yield image.resize((width, height), Image.Resampling.BOX)


def rpm():
    return track([WHITE]*22 + [LIGHT]*8 + [RED]*10, 683, 34, 8, 3, 30)


def torque():
    return track([BLUE]*15 + ["#2f8ae0"]*15, 681, 22, 6, 3)


def temperatures():
    for color in (BLUE, LIGHT, RED):
        yield from track([color]*32, 257, 14, 0, 2)
