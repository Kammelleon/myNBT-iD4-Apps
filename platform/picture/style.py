# SPDX-License-Identifier: GPL-3.0-only
# rasterize slanted numerals, labels and segmented bars for transparent instrument panels
import os
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

WHITE = (234, 237, 243)
GRAY = (164, 170, 182)
FONTS = Path(os.environ.get("NBT_FONTS", Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts"))
GREEN = [(95, 255, 138), (25, 196, 76), (63, 224, 98), (19, 150, 62)]
ORANGE = [(255, 199, 112), (251, 138, 35), (242, 87, 20)]
RED = [(255, 123, 98), (227, 51, 27), (165, 23, 12)]


def label(image, text, x, y, size, color=WHITE, align=0, font="arialbi.ttf"):
    face = ImageFont.truetype(str(FONTS / font), size)
    left, top, right, bottom = face.getbbox(text)
    origin = round(x - align * (right - left) - left), round(y - (bottom + top) / 2)
    ImageDraw.Draw(image).text(origin, text, font=face, fill=color)


def digit(ch, size):
    factor = 5
    mask = Image.new("L", (61 * factor, 72 * factor))
    brush = ImageDraw.Draw(mask)

    def shape(points):
        brush.polygon([(round((x + 1 + (70 - y) / 6) * factor), round(y * factor)) for x, y in points], fill=255)

    def horizontal(y):
        shape([(0, y), (8, y - 5.3), (38, y - 5.3), (46, y), (38, y + 5.3), (8, y + 5.3)])

    def vertical(x, y):
        shape([(x, y + 3), (x + 6, y - 1), (x + 11, y + 2), (x + 11, y + 23), (x + 5, y + 29), (x, y + 24)])

    segments = ("abcdef", "bc", "abdeg", "abcdg", "bcfg", "acdfg", "acdefg", "abc", "abcdefg", "abcdfg", "g", "")
    for key in segments[ch]:
        if key in "adg":
            horizontal({"a": 6.6, "d": 65, "g": 36}[key])
        else:
            vertical(35 if key in "bc" else 0, 7 if key in "bf" else 36)
    glyph = Image.new("RGBA", size, WHITE)
    glyph.putalpha(mask.resize(size, Image.Resampling.LANCZOS))
    clean = Image.new("RGBA", size)
    clean.paste(glyph, (0, 0), glyph.getchannel("A").point([0] + [255] * 255))
    return clean


def gradient(colors, y):
    segment = y * (len(colors) - 1)
    k = min(len(colors) - 2, int(segment))
    return tuple(round(a + (b - a) * (segment - k)) for a, b in zip(colors[k], colors[k + 1]))


def strip(width, height, count, tilt, lit, palette=None):
    scale = 6
    image = Image.new("RGBA", (width * scale, height * scale))
    draw = ImageDraw.Draw(image)
    step = (width - tilt) / count
    for i in range(count):
        colors = ORANGE
        if palette is not None:
            colors = palette
        elif count == 25:
            colors = GREEN if i < 20 else ORANGE if i < 23 else RED
        for y in range(image.height):
            f = y / (image.height - 1)
            start = round(scale * (i * step + tilt * (1 - f)))
            end = start + round(scale * (step - max(2, 4 * width / 710)))
            if lit:
                draw.line((start, y, end, y), gradient(colors, f))
            else:
                draw.line((start, y, end, y), (84, 93, 108, 235))
                if scale <= y < image.height - scale:
                    draw.line((start + scale, y, end - scale, y), (11, 14, 20))
    return image.resize((width, height), Image.Resampling.BOX)


