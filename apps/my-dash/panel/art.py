# SPDX-License-Identifier: GPL-3.0-only
# digits, slanted bars and marks of the My BMW page
import math

from PIL import Image, ImageDraw

from draw import BLUE, GRAY, LIGHT, OFF, RED, WHITE, font

COLD = "#81c4ff"
WATER_LOW, WATER_HIGH = 70, 115  # coolant target
PRESSURE_FULL = 60  # tenths of a bar at the end of the oil pressure bar


def pitch(size):
    return math.ceil(max(font(size, "Bold").getlength(c) for c in "0123456789"))


def picture(w, h, text, x, y, size, color, anchor, weight="Bold"):
    im = Image.new("RGBA", (w, h))
    if text.strip():
        ImageDraw.Draw(im).text((x, y), text, color, font=font(size, weight), anchor=anchor)
    return im


# 0-9, minus, blank; dotted ones have the point on their right in a wider image
def numerals(size, color, dot=0):
    p = pitch(size)
    for c in "0123456789− ":
        im = picture(p + dot, size + 2, c, p / 2, size - 4, size, color, "ms")
        if dot and c.isdigit():
            ImageDraw.Draw(im).text((p + dot / 2, size - 4), ".", color, font=font(size, "Bold"), anchor="ms")
        yield im


# the two digits before a last one in one image: 0.0 to 2.9, blank, 1 to 9 as tens
def leads(size, color, dot):
    p, plain, dotted = pitch(size), list(numerals(size, color)), list(numerals(size, color, dot))
    for v in range(40):
        im = Image.new("RGBA", (2 * p + dot, size + 2))
        if v < 30:
            im.paste(dotted[v // 10], (0, 0))
        if v != 30:
            im.paste(plain[v % 10], (p + dot, 0))
        yield im


# slanted segments like those of the other pages
def bars(w, h, n, colors, dims=None):
    tilt = round(h / 4) + 1
    for lit in range(n + 1):
        im = Image.new("RGBA", (w * 4, h * 4))
        d = ImageDraw.Draw(im)
        for i in range(n):
            a, b = round(i * (w - tilt) / n * 4), round(((i + 1) * (w - tilt) / n - 3) * 4)
            fill = colors[i] if i < lit else (dims[i] if dims else OFF)
            d.polygon([(a + tilt * 4, 0), (b + tilt * 4, 0), (b, h * 4 - 1), (a, h * 4 - 1)], fill=fill)
        yield im.resize((w, h), Image.Resampling.BOX)


# one white segment of such a bar, for the peak
def segments(w, h, n):
    tilt = round(h / 4) + 1
    yield Image.new("RGBA", (w, h))
    for i in range(n):
        im = Image.new("RGBA", (w * 4, h * 4))
        a, b = round(i * (w - tilt) / n * 4), round(((i + 1) * (w - tilt) / n - 3) * 4)
        ImageDraw.Draw(im).polygon([(a + tilt * 4, 0), (b + tilt * 4, 0), (b, h * 4 - 1), (a, h * 4 - 1)], fill=WHITE)
        yield im.resize((w, h), Image.Resampling.BOX)


# a target: the one tile of a bar of bars() that its place falls on, in red; left, top: where that bar starts in im
def target_tile(im, left, top, w, h, n, place):
    tilt = round(h / 4) + 1
    step = (w - tilt) / n
    i = min(n - 1, max(0, round((place - (tilt + step - 3) / 2) / step)))
    tile = Image.new("RGBA", (w * 4, h * 4))
    a, b = round(i * step * 4), round(((i + 1) * step - 3) * 4)
    ImageDraw.Draw(tile).polygon([(a + tilt * 4, 0), (b + tilt * 4, 0), (b, h * 4 - 1), (a, h * 4 - 1)], fill=RED)
    tile = tile.resize((w, h), Image.Resampling.BOX)
    # few steps of the soft edge, or the three hundred marks pass the package limit
    tile.putalpha(tile.getchannel("A").point([round(a / 85) * 85 for a in range(256)]))
    im.alpha_composite(tile, (left, top))


# the marks over a bar of w x h and n tiles, 5 above it and 2 left of it: none, then steps + 1 places
def markers(w, h, n, height, steps=100):
    yield Image.new("RGBA", (w + 4, height))
    for k in range(steps + 1):
        im = Image.new("RGBA", (w + 4, height))
        target_tile(im, 2, 5, w, h, n, k * (w - 1) / steps)
        yield im


def warmth(hot):
    zones = [40 + i * 5 for i in range(24)]
    return list(bars(312, 9, 24, [BLUE if z < 79 else RED if z >= hot else WHITE for z in zones],
                     ["#0d2438" if z < 79 else "#3a1216" if z >= hot else OFF for z in zones]))


# charge air on 0 to 90 degrees
def air_bar(hot):
    zones = [(i + 1) * 90 / 24 for i in range(24)]
    return list(bars(312, 9, 24, [RED if z > hot else LIGHT for z in zones],
                     ["#3a1216" if z > hot else OFF for z in zones]))


def value_and_unit(text, unit, width=130):
    im = picture(width, 46, text, 0, 40, 44, WHITE, "ls")
    x = font(44, "Bold").getlength(text) + 6
    ImageDraw.Draw(im).text((x, 40), unit, GRAY, font=font(20), anchor="ls")
    return im


# the oil pressure's target like the coolant's below, 0.0 to 6.0 bar, then a dash and a blank for a diesel; or in psi
def pressure_targets(psi=False):
    for v in range(PRESSURE_FULL + 1 if psi else PRESSURE_FULL + 3):
        im = Image.new("RGBA", (316, 44))
        d = ImageDraw.Draw(im)
        text = str(round(v * 1.45038)) if psi else f"{v / 10:.1f}"
        if v <= PRESSURE_FULL:
            target_tile(im, 2, 30, 312, 9, 24, v * 311 / PRESSURE_FULL)
        else:
            text = "−" if v == PRESSURE_FULL + 1 else ""
        d.text((242, 18), text, GRAY, font=font(18, "Bold"), anchor="rs")
        yield im


# the coolant's target as a number above its bar and as a mark on it, on the bar's scale of 40 to 160 degrees
def water_targets(fahrenheit=False):
    for v in [*range(WATER_LOW, WATER_HIGH + 1), None]:
        im = Image.new("RGBA", (312, 42))
        d = ImageDraw.Draw(im)
        d.text((190, 18), "−" if v is None else str(round(v * 9 / 5 + 32) if fahrenheit else v), GRAY, font=font(18, "Bold"), anchor="rs")
        if v is not None:
            target_tile(im, 0, 28, 312, 9, 24, (v - 40) / 120 * 309)
        yield im
