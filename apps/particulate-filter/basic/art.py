# SPDX-License-Identifier: GPL-3.0-only
# the way since the last regeneration, the steps between the ones before and three readings
from PIL import Image, ImageDraw

from draw import OFF, SCALE, WHITE, font, frame, label, spread, track
from words import FIRE

LEFT = 690  # where the right side starts; beside iDrive's split screen it is not there
SKY, STEEL, FULL = "#81c4ff", "#2f8ae0", "#16588e"
WAY, WAY_LEVELS, WAY_SPOT = (668, 22), 40, (18, 78)  # up to 1000 km
PAST, PAST_LEVELS, STEP, FOOT = 102, 12, 9.8, 340  # the columns, up to 600 km
SMALL, SMALL_LEVELS = (257, 14), 32
READINGS = (("SOOT (CALC.)", "G", ("0", "20", "40")), ("EXHAUST", None, None), ("PRESSURE DROP", "MBAR", ("0", "100", "200")))
HEAT = {False: ("°C", ("0", "400", "800")), True: ("°F", ("32", "752", "1472"))}


def column_left(i):
    return 24 + i * 140


def ways():
    for color in (SKY, FIRE):
        yield from track([color] * WAY_LEVELS, *WAY, 5, 3)


# nothing, then the average's mark at the end of each segment
def markers():
    size, fine = (WAY[0] + 10, 34), 4
    yield Image.new("RGBA", size)
    for i in range(WAY_LEVELS + 1):
        image = Image.new("RGBA", (size[0] * fine, size[1] * fine))
        x, foot = (1 + (WAY[0] - 5) * i / WAY_LEVELS) * fine, size[1] * fine
        ImageDraw.Draw(image).polygon([(x + 28, 0), (x + 40, 0), (x + 12, foot), (x, foot)], WHITE)
        yield image.resize(size, Image.Resampling.BOX)


def columns():
    height, fine = round(STEP * PAST_LEVELS), 4
    for color in (STEEL, SKY, FIRE):
        for lit in range(PAST_LEVELS + 1):
            image = Image.new("RGBA", (PAST * fine, height * fine))
            draw = ImageDraw.Draw(image)
            for k in range(PAST_LEVELS):
                y = height - k * STEP
                points = [(3, y - 7.5), (PAST - 1, y - 7.5), (PAST - 4, y), (0, y)]
                draw.polygon([(px * fine, py * fine) for px, py in points], color if k < lit else OFF)
            yield image.resize((PAST, height), Image.Resampling.BOX)


def small():
    for color in (FULL, FIRE):
        yield from track([color] * SMALL_LEVELS, *SMALL, 0, 2)


def left_backdrop(miles):
    image, unit = frame().crop((0, 0, LEFT, 374)), "MI" if miles else "KM"
    label(image, "SINCE LAST REGENERATION", 18, 64, 20, 3)
    label(image, unit, 662, 66, 20)
    label(image, "0", 18, 122, 16, 1, SCALE)
    label(image, "621" if miles else "1000", 658, 122, 16, 1, SCALE)
    label(image, "AVERAGE", 270, 128, 16, 2, SCALE)
    label(image, unit, 402, 128, 16, 1, SCALE)
    label(image, ("MILES" if miles else "KM") + " BETWEEN REGENERATIONS", 18, 166, 18, 3)
    for i, name in enumerate(("4 AGO", "3 AGO", "2 AGO", "LAST", "NOW")):
        text = font(17).getlength(name) + len(name) - 1
        label(image, name, column_left(i) + (PAST - text) / 2, FOOT + 25, 17, 1, SCALE)
    return image


def right_backdrop(fahrenheit):
    image = frame().crop((LEFT, 0, 1024, 374))
    for i, (name, unit, marks) in enumerate(READINGS):
        if not unit:
            unit, marks = HEAT[fahrenheit]
        y = 72 + 116 * i
        label(image, name, 763 - LEFT, y - 34, 18, 3)
        label(image, unit, 1020 - LEFT - font(19).getlength(unit) - len(unit) + 1, y, 19, 1)
        spread(image, marks, 763 - LEFT, 1020 - LEFT, y + 48, 14, 0, False)
    return image
