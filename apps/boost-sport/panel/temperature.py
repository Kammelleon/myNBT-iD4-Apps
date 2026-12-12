# SPDX-License-Identifier: GPL-3.0-only
# temperature scales and their dim and illuminated tracks
from PIL import Image, ImageDraw

from art import GRAY, WHITE, label

# display bands in °C, with red markers at the N55 component protection thresholds
COOLANT = (90, 109, 117, 125)  # green, amber, red, deep red
OIL = (80, 140, 150, 158)
MAX_C = 160
LEFT, WIDTH, HEIGHT = 783, 286, 21
BLUE, GREEN, AMBER, RED, DEEP = (42, 178, 252), (54, 220, 99), (255, 158, 42), (255, 61, 43), (181, 16, 29)
TEXT_RED = (255, 99, 87)


def position(temp_c):
    return round(temp_c * (WIDTH - 1) / MAX_C)


def track(bands, active):
    image = Image.new("RGBA", (WIDTH, HEIGHT))
    palette = [BLUE, GREEN, AMBER, RED, DEEP]
    for x in range(WIDTH):
        zone = sum(x >= position(temp_c) for temp_c in bands)
        for y in range(HEIGHT):
            scale = .94 + .24 * (1 - y / HEIGHT) if active else .17
            if y < 2:
                scale = 1.15 if active else .80
            if any(x == position(t) for t in range(10, MAX_C, 10)):
                scale *= .48
            rgb = tuple(min(255, round(c * scale)) for c in palette[zone])
            image.putpixel((x, y), rgb)
    return image


def scale(image, name, top, bands):
    label(image, name, 926, top + 20, 19, GRAY, .5)
    draw = ImageDraw.Draw(image)
    baseline = top + 125 + HEIGHT
    red = bands[2]
    for temp_c in range(0, MAX_C + 1, 10):
        x = LEFT + position(temp_c)
        major = temp_c % 40 == 0
        if abs(temp_c - red) < 8:
            continue
        draw.line((x, baseline, x, baseline + (7 if major else 3)), GRAY)
        if major:
            shift = 8 if temp_c == MAX_C else 0
            label(image, str(temp_c), x + shift, baseline + 21, 15, GRAY, .5)
    x = LEFT + position(red)
    draw.line((x, baseline - HEIGHT - 5, x, baseline - HEIGHT - 1), TEXT_RED, 2)
    draw.line((x, baseline, x, baseline + 9), TEXT_RED, 2)
    label(image, str(red), x - (8 if red > MAX_C - 20 else 0), baseline + 21, 16, TEXT_RED, .5)


def readings(canvas):
    for name, top, bands in (("coolant", 0, COOLANT), ("oil", 195, OIL)):
        canvas.number(name, 1000, top + 65, 50, 56, 3)
        size = canvas.xy(WIDTH, HEIGHT)
        states = (track(bands, on).resize(size, Image.Resampling.LANCZOS) for on in (False, True))
        canvas.add(name + "_bar", canvas.xy(LEFT, top + 125), size, 0, name, states)
