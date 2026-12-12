# SPDX-License-Identifier: GPL-3.0-only
from io import BytesIO
from math import sin, pi

from PIL import Image, ImageDraw


def ramp(*stops):
    colors = []
    for i in range(15):
        p = i * (len(stops) - 1) / 15
        a, b = stops[int(p):int(p)+2]
        colors.append(tuple(round(x + (y - x) * (p % 1)) for x, y in zip(a, b)))
    return colors


STEEL, BLUE, AMBER, RED = 1, 16, 31, 46
COLORS = ([(0, 0, 0)] +
          ramp((9, 10, 12), (43, 46, 50), (133, 140, 144), (225, 228, 223)) +
          ramp((5, 28, 62), (10, 105, 201), (41, 183, 255), (196, 245, 255)) +
          ramp((88, 17, 7), (222, 61, 8), (255, 158, 30), (255, 245, 182)) +
          ramp((53, 3, 7), (159, 6, 12), (246, 30, 20), (255, 117, 78)) +
          [(255, 248, 215), (255, 224, 161), (255, 255, 255)])
PALETTE = bytes(channel for color in COLORS for channel in color)
WIDTH, HEIGHT = 820, 70
LEFT = 10


def canvas(size):
    im = Image.new("P", size)
    im.putpalette(PALETTE)
    return im


def track(hot):
    im = canvas((WIDTH, HEIGHT))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((5, 11, 814, 56), 6, fill=2, outline=7)
    d.line((11, 12, 808, 12), fill=13)
    d.line((11, 55, 808, 55), fill=5)
    for i in range(32):
        x = LEFT + i * 25
        for y in range(36):
            shade = round((3 if i * 5 < hot else 5) * sin(pi * y / 36))
            color = STEEL + 1 if i * 5 < hot else RED
            d.line((x, 16 + y, x + 22, 16 + y), fill=color + shade)
    for n in range(0, 161, 10):
        x = LEFT + n * 5
        d.rectangle((x-1, 58, x, 68 if n % 20 == 0 else 62), fill=10 if n % 20 == 0 else 7)
    return im


def frame(empty, hot, value):
    im = empty.copy()
    d = ImageDraw.Draw(im)
    if value is not None:
        color = BLUE if value < 80 else RED if value >= hot else AMBER
        end = LEFT + value * 5
        for y in range(36):
            level = 3 + round(10 * sin(pi * (y+2) / 39) ** .8)
            if value:
                d.line((LEFT, y+16, end-1, y+16), fill=color + level)
        for x in range(LEFT + 25, end, 25):
            d.rectangle((x-2, 16, x-1, 51), fill=color)
        d.rectangle((end-2, 15, end+1, 52), fill=63)
    return im


def icon(oil):
    im = canvas((58, 42))
    d = ImageDraw.Draw(im)
    if oil:
        d.line([(2, 11), (12, 11), (12, 25), (2, 15), (2, 10)], fill=62, width=3)
        d.line([(12, 11), (31, 11), (36, 16), (50, 9), (53, 12), (35, 29),
                (12, 29), (12, 10)], fill=62, width=3, joint="curve")
        d.line((16, 5, 29, 5), fill=62, width=3)
        d.line((22, 5, 22, 11), fill=62, width=3)
        d.polygon([(51, 19), (47, 28), (55, 28)], fill=62)
        d.ellipse((47, 24, 55, 32), fill=62)
    else:
        d.rounded_rectangle((19, 1, 28, 24), 4, outline=62, width=3)
        d.ellipse((16, 15, 31, 29), fill=62)
        for y in (3, 9, 15):
            d.line((32, y, 40, y), fill=62, width=3)
        for y in (29, 36):
            d.line([(x, y + (3 if i % 2 else 0)) for i, x in enumerate(range(1, 51, 8))],
                   fill=62, width=3, joint="curve")
    return im


def png(im):
    stream = BytesIO()
    im.save(stream, "PNG", transparency=0, optimize=True)
    return stream.getvalue()


def frames():
    for base, hot in ((56000, 117), (56200, 140)):
        empty = track(hot)
        yield base, png(frame(empty, hot, None))
        for value in range(161):
            yield base + 1 + value, png(frame(empty, hot, value))
        yield base + 162, png(icon(base == 56200))
