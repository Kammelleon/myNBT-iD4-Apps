# SPDX-License-Identifier: GPL-3.0-only
# pack the Sport-style temperature glyphs and segmented bars
from pathlib import Path
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "platform/picture"))
from style import FONTS, GRAY, ORANGE, RED, WHITE, digit, label, strip

from layout import BAR_HEIGHT, BAR_WIDTH, LEFT, TILT, pack

BLUE = [(130, 207, 255), (52, 161, 249), (21, 100, 203)]


def title(text, size, point, color=WHITE, align=0):
    image = Image.new("RGBA", size)
    label(image, text, size[0] * align, size[1] / 2, point, color, align)
    return image


def glyphs():
    face = ImageFont.truetype(str(FONTS / "arialbi.ttf"), 18)
    image = Image.new("RGBA", (23, 24))
    for code in range(32, 128):
        ch = chr(code) if code < 127 else "\u00b0"
        tile = image.copy()
        left, _, _, _ = face.getbbox(ch, anchor="ls")
        ImageDraw.Draw(tile).text((-min(0, left), 18), ch, font=face, fill=WHITE, anchor="ls")
        yield tile, round(face.getlength(ch)) + 1


def assets(tiles):
    for name in ("Coolant", "Engine oil", "Transmission"):
        yield name.lower().replace(" ", "_"), LEFT, 5, [title(name.upper(), (225, 34), 25)], 1
    yield "digits", 830, 5, [digit(i, (28, 33)) for i in range(12)], 4
    yield "degrees", 944, 8, [title("°C", (36, 27), 23)], 1
    for name, palette in (("blue", BLUE), ("amber", ORANGE), ("red", RED)):
        images = [strip(BAR_WIDTH, BAR_HEIGHT, 32, TILT, lit, palette) for lit in (False, True)]
        yield name, LEFT, 39, images, TILT
    scale = Image.new("RGBA", (BAR_WIDTH + 24, 21))
    for value in range(0, 161, 20):
        x = 12 + TILT / 2 + value * (BAR_WIDTH - TILT) / 160
        label(scale, str(value), x, 10, 15, GRAY, .5, "segoeuii.ttf")
    yield "ticks", LEFT - 12, 63, [scale], 1
    yield "letters", 0, 0, tiles, 1


def generate(folder):
    tiles, widths = zip(*glyphs())
    pack(folder, assets(tiles), widths)


if __name__ == "__main__":
    generate(Path(sys.argv[1]))
