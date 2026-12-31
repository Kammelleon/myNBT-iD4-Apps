# SPDX-License-Identifier: GPL-3.0-only
# the symbols of the drive, the flap, the maps and the cooling, and the four buttons
import math

from PIL import Image, ImageDraw

from draw import GRAY, LIGHT, RED, WHITE, drawn_width, font, word

DIM = "#59636f"


# text behind a symbol; an arrow marks a setting that is on its way
def caption(im, x, text, color):
    size = 22
    while x + drawn_width(text, size, "Bold") > im.width:
        size -= 1
    word(im, text, x, 25, size, color)
    return im


# four wheels with their shafts, the driven ones lit: unknown, the three modes, the three on their way, three faults
def drive_icons():
    for state, text, color in ((None, "xDrive", GRAY), (0, "4WD", LIGHT), (1, "2WD", RED), (2, "SPORT", WHITE),
                               (None, "→ 4WD", WHITE), (None, "→ 2WD", WHITE), (None, "→ SPORT", WHITE),
                               (None, "FAILED", RED), (None, "ENGINE OFF", RED), (None, "NOT SET UP", GRAY)):
        im = Image.new("RGBA", (150 * 4, 34 * 4))
        d = ImageDraw.Draw(im)
        front = LIGHT if state in (0, 2) else DIM
        rear = DIM if state is None else LIGHT if state == 0 else WHITE

        def box(x0, y0, x1, y1, color):
            d.rectangle([x0 * 4, y0 * 4, x1 * 4 - 1, y1 * 4 - 1], fill=color)
        for x, c in ((0, front), (33, rear)):  # the front axle on the left
            box(x, 3, x + 13, 10, c)
            box(x, 24, x + 13, 31, c)
            box(x + 5, 10, x + 8, 24, c)
        box(8, 15, 38, 19, front)
        if state == 1:  # the shaft to the front axle is cut
            box(8, 15, 38, 19, (0, 0, 0, 0))
            box(24, 15, 38, 19, WHITE)
        yield caption(im.resize((150, 34), Image.Resampling.BOX), 56, text, color)


# the tail pipe from behind with its flap: across it when closed, edge-on when open. Measured, forced, on their
# way, two faults
def flap_icons():
    for state, text, color in ((None, "FLAP", GRAY), (True, "FLAP OPEN", LIGHT), (False, "FLAP CLOSED", GRAY),
                               (True, "FORCED OPEN", WHITE), (False, "FORCED SHUT", WHITE),
                               (None, "→ AUTO", WHITE), (None, "→ OPEN", WHITE), (None, "→ CLOSED", WHITE),
                               (None, "FAILED", RED), (None, "NOT SET UP", GRAY)):
        im = Image.new("RGBA", (170 * 4, 34 * 4))
        d = ImageDraw.Draw(im)
        pipe = DIM if state is None else color
        d.ellipse([2 * 4, 3 * 4, 30 * 4, 31 * 4], outline=pipe, width=12)
        if state is False:
            d.ellipse([7 * 4, 8 * 4, 25 * 4, 26 * 4], fill=pipe)
        elif state:
            d.rectangle([6 * 4, 15 * 4, 26 * 4, 19 * 4 - 1], fill=pipe)
        yield caption(im.resize((170, 34), Image.Resampling.BOX), 40, text, color)


# a radiator fan seen from the front: five swept blades in their ring, drawn four times as large
def fan(size, color):
    s = size * 4
    im = Image.new("RGBA", (s, s))
    d = ImageDraw.Draw(im)

    def at(radius, degrees):
        a = math.radians(degrees)
        return s / 2 + radius * s * math.cos(a), s / 2 + radius * s * math.sin(a)
    # an edge turns by 50 degrees on its way out, and a blade gets wider
    way = [i / 12 for i in range(13)]
    for turn in range(0, 360, 72):
        front = [at(.1 + .29 * w, turn + 50 * w) for w in way]
        back = [at(.1 + .29 * w, turn + 50 * w + 38 + 6 * w) for w in way]
        d.polygon(front + back[::-1], fill=color)
    d.ellipse([s * .37, s * .37, s * .63, s * .63], fill=color)
    d.ellipse([s * .45, s * .45, s * .55, s * .55], fill=(0, 0, 0, 0))
    d.ellipse([s * .01, s * .01, s * .99, s * .99], outline=color, width=round(s * .06))
    return im.resize((size, size), Image.Resampling.BOX)


# the four maps in a row: the last one accepted on a light tile, the one on its way in a frame, two faults
def map_icons():
    for lit, coming, text in ([(None, None, "")] + [(i, None, "") for i in range(4)] +
                              [(None, i, "") for i in range(4)] + [(None, None, "FAILED"), (None, None, "STOP CAR")]):
        im = Image.new("RGBA", (150 * 4, 34 * 4))
        d = ImageDraw.Draw(im)
        for i in range(4) if not text else ():
            place = [(i * 36 + 2) * 4, 3 * 4, (i * 36 + 32) * 4, 31 * 4]
            if i == lit:
                d.rounded_rectangle(place, 20, fill=LIGHT)
            elif i == coming:
                d.rounded_rectangle(place, 20, outline=WHITE, width=8)
        im = im.resize((150, 34), Image.Resampling.BOX)
        d = ImageDraw.Draw(im)
        for i in range(4) if not text else ():
            color = "#000000" if i == lit else WHITE if i == coming else GRAY
            d.text((i * 36 + 17, 25), str(i + 1), color, font=font(22, "Bold"), anchor="ms")
        yield caption(im, 2, text, RED) if text else im


# the fan: normal, maximum, the two on their way, two faults
def cooling_icons():
    for text, color in (("", DIM), ("MAX", LIGHT), ("→ AUTO", WHITE), ("→ MAX", WHITE), ("FAILED", RED),
                        ("ENGINE OFF", RED)):
        im = Image.new("RGBA", (150, 34))
        im.alpha_composite(fan(32, LIGHT if text == "MAX" else DIM), (0, 1))
        yield caption(im, 40, text, color) if text else im


# a pile of sheets seen from the side, the top one full: the engine maps
def sheets(d):
    for y in (35, 26, 17):
        d.polygon([(x * 8, (y + v) * 8) for x, v in ((26, -11), (47, 0), (26, 11), (5, 0))],
                  fill=WHITE if y == 17 else (0, 0, 0, 0))
        d.line([(x * 8, (y + v) * 8) for x, v in ((5, 0), (26, 11), (47, 0))], fill=WHITE, width=30, joint="curve")


# the buttons under iDrive's flag: the exhaust flap, the drive, the engine map and the cooling
def buttons():
    for kind in ("flap", "drive", "map", "cooling"):
        im = Image.new("RGBA", (52 * 8, 52 * 8))
        d = ImageDraw.Draw(im)

        def box(x0, y0, x1, y1):
            d.rectangle([x0 * 8, y0 * 8, x1 * 8 - 1, y1 * 8 - 1], fill=WHITE)
        if kind == "flap":
            d.ellipse([8 * 8, 8 * 8, 44 * 8, 44 * 8], outline=WHITE, width=32)
            d.polygon([(x * 8, y * 8) for x, y in ((15, 33), (18, 36), (37, 19), (34, 16))], fill=WHITE)
        elif kind == "map":
            sheets(d)
        elif kind == "cooling":
            im.paste(fan(52 * 8 - 48, WHITE), (24, 24))
        else:  # seen from above, the front axle on top
            for y in (7, 32):
                box(9, y, 16, y + 13)
                box(36, y, 43, y + 13)
                box(16, y + 5, 36, y + 8)
            box(24, 13, 28, 39)
            d.ellipse([20 * 8, 20 * 8, 32 * 8, 32 * 8], fill=WHITE)
        yield im.resize((52, 52), Image.Resampling.BOX)
