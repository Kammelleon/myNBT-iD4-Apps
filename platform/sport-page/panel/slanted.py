# SPDX-License-Identifier: GPL-3.0-only
# the slanted captions, numerals and marks of the M dashboards
import math

from PIL import Image, ImageDraw

from draw import GRAY, WHITE, font

LIGHT, BLUE, VIOLET, RED = (129, 196, 255), (28, 105, 212), (120, 50, 150), (231, 34, 46)
SLANT = math.tan(math.radians(9))
FINE = 4  # drawn this much larger, then reduced


# full RGBA as in the head unit's own images, but few colours, which makes the file far smaller
def flat(image, colors=32):
    return image.quantize(colors, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE).convert("RGBA")


def mix(a, b, t):
    return tuple(round(x + (y - x) * t) for x, y in zip(a, b))


# the M colours as one run of light, t from 0 to 1
def m_color(t):
    stops = ((0, LIGHT), (.38, BLUE), (.68, VIOLET), (.86, RED), (1, RED))
    for (p, a), (q, b) in zip(stops, stops[1:]):
        if t <= q:
            return mix(a, b, (t - p) / (q - p))
    return RED


# light blue to blue only, where a high value is no warning
def cool(t):
    return mix(LIGHT, BLUE, t)


def text_width(text, size, weight="Medium", spacing=0):
    face = font(size * FINE, weight)
    return (sum(face.getlength(char) + spacing * FINE for char in text) - spacing * FINE) / FINE


# anchor: l, m or r of the text at x, which leans to the right above its baseline
def write(image, text, x, baseline, size, color=GRAY, weight="Medium", spacing=0, anchor="l"):
    x -= text_width(text, size, weight, spacing) * {"l": 0, "m": .5, "r": 1}[anchor]
    face = font(size * FINE, weight)
    large = Image.new("RGBA", (image.width * FINE, round(size * 1.5) * FINE))
    draw, line, left = ImageDraw.Draw(large), round(size * 1.15) * FINE, x * FINE
    for char in text:
        draw.text((left, line), char, color, font=face, anchor="ls")
        left += face.getlength(char) + spacing * FINE
    lean = (1, SLANT, -line * SLANT, 0, 1, 0)
    row = large.transform(large.size, Image.Transform.AFFINE, lean, Image.Resampling.BICUBIC)
    row = row.resize((image.width, large.height // FINE), Image.Resampling.LANCZOS)
    layer = Image.new("RGBA", image.size)
    layer.paste(row, (0, baseline - line // FINE))
    image.alpha_composite(layer)


def caption(image, text, x, baseline, size=19, anchor="l", color=GRAY):
    write(image, text, x, baseline, size, color, spacing=1.6, anchor=anchor)


def cell(size):
    return round(text_width("0", size, "Bold")) + max(1, size // 40)


# ten digits, a minus sign and a blank; each is wider than its cell by a margin for the lean on both sides
MARGIN = 6


def numerals(size, color=WHITE):
    for char in "0123456789− ":
        image = Image.new("RGBA", (cell(size) + 2 * MARGIN, round(size * .82)))
        if char != " ":
            write(image, char, image.width / 2 - size * .055, image.height - 4, size, color, "Bold", anchor="m")
        yield flat(image, 24)


def stripes(image, x, y, width=28, height=6, gap=5):
    large = Image.new("RGBA", image.size).resize((image.width * FINE, height * FINE))
    draw, lean = ImageDraw.Draw(large), height * FINE * .45
    for i, color in enumerate((LIGHT, BLUE, RED)):
        left = (x + i * (width + gap)) * FINE
        right = left + width * FINE
        draw.polygon([(left+lean, 0), (right+lean, 0), (right, height*FINE), (left, height*FINE)], color)
    image.alpha_composite(large.resize((image.width, height), Image.Resampling.LANCZOS), (0, y))


# a thin line that fades out at both ends
def hairline(image, x0, y0, x1, y1, alpha=80):
    draw, steps = ImageDraw.Draw(image), 60
    for i in range(steps):
        a, b = i / steps, (i + 1) / steps
        points = [(x0 + (x1-x0)*t, y0 + (y1-y0)*t) for t in (a, b)]
        draw.line(points, (255, 255, 255, round(alpha * (1 - (2*a - 1) ** 2))), 1)
