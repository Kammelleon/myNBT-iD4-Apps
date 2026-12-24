# SPDX-License-Identifier: GPL-3.0-only
# the Health rings, target pointers and temperature scales
from pathlib import Path
import re

from PIL import Image, ImageDraw

from band import Band
from dial import Dial, START, SWEEP
from slanted import RED, caption, cool, flat, hairline, stripes, write

RING = Dial(230, sectors=6, color=cool)
BAND = Band(250, 9, sectors=6, color=cool)
SCALES = Path(__file__).resolve().parents[1] / "scales.inc"
TEMPS = re.findall(r'SCALE\(\w+, "([^"]+)", (\d+), (\d+), (\d+)\)', SCALES.read_text())
assert len(TEMPS) == 3


def markers():
    yield Image.new("RGBA", (230, 230))
    for step in range(RING.count+1):
        angle = START - step * SWEEP / RING.count
        image = RING.large()
        points = [RING.at(RING.outer+6, angle+d) for d in (-4, 4)]
        ImageDraw.Draw(image).polygon(points + [RING.at(RING.inner+5, angle)], RED)
        yield flat(RING.reduced(image))


def temperatures(image, fahrenheit):
    for i, (name, *scale) in enumerate(TEMPS):
        y = 84 + 108*i
        caption(image, name, 764, y, 22)
        write(image, "°F" if fahrenheit else "°C", 976, y, 26)
        image.alpha_composite(BAND.track(), (756, y+14))
        labels = [str(round(int(t)*1.8 + 32)) for t in scale] if fahrenheit else scale
        image.alpha_composite(BAND.numbers([(n, k/2) for k, n in enumerate(labels)], 15), (756, y+26))


def bars():
    for lit in range(BAND.count+1):
        yield flat(BAND.drawn((i, cool(i/(BAND.count-1))) for i in range(lit)), 16)
    yield flat(BAND.drawn((i, RED) for i in range(BAND.count)))


def backdrop(width, pitch, psi, fahrenheit=False, diesel=False):
    image = Image.new("RGBA", (width, 374))
    stripes(image, 8, 10)
    boost = ("BOOST PSI", ("0", "14.5", "29")) if psi else ("BOOST BAR", ("0", "1", "2"))
    rows = (boost, ("RAIL BAR", ("0", "100", "200")), ("LAMBDA", ("0.6", "1", "1.4")))
    if diesel:
        boost = (boost[0], ("0", "21.8", "43.5") if psi else ("0", "1.5", "3"))
        rows = (boost, ("RAIL BAR", ("0", "1250", "2500")), ("LAMBDA", ("1", "2.5", "4")))
    for i, (name, labels) in enumerate(rows):
        left = i*pitch
        image.alpha_composite(RING.ring(), (left, 60))
        image.alpha_composite(RING.numbers([(s, k/2) for k, s in enumerate(labels)], 16), (left, 60))
        if i < 2 or not diesel:
            caption(image, "TARGET", left+115, 250, 16, "m")
        caption(image, name, left+115, 322, 22, "m")
    if width == 1024:
        hairline(image, 742, 20, 720, 350, 90)
        temperatures(image, fahrenheit)
    return flat(image, 40 if diesel else 64)  # both sets have to fit in the size limit of the images
