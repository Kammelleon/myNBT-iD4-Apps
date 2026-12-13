# SPDX-License-Identifier: GPL-3.0-only
# rasterize the captions, marks and Saira Condensed numerals that sit on iDrive's own background
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

WHITE, GRAY, SCALE = "#f2f4f7", "#8f99a6", "#7d8794"
LIGHT, BLUE, RED = "#81c4ff", "#16588e", "#e7222e"
RPM_LIMITS = (6000, 7000, 8000, 9000)
NM_STEPS = {500: 100, 600: 150, 640: 160, 700: 175, 750: 150, 800: 200, 900: 150, 1000: 200}


def font(size, weight="Medium"):
    return ImageFont.truetype(Path(__file__).parent / "fonts" / f"SairaCondensed-{weight}.ttf", size)


def label(image, text, x, baseline, size, spacing=0, color=GRAY):
    face = font(size)
    draw = ImageDraw.Draw(image)
    for char in text:
        draw.text((round(x), baseline), char, color, font=face, anchor="ls")
        x += face.getlength(char) + spacing


def spread(image, texts, left, right, baseline, size, spacing, red=True):
    face = font(size)
    widths = [face.getlength(text) + spacing * (len(text)-1) for text in texts]
    gap = (right - left - sum(widths)) / (len(texts)-1)
    for text, width in zip(texts, widths):
        color = RED if red and text == texts[-1] else SCALE
        label(image, text, left, baseline, size, spacing, color)
        left += width + gap


# each number sits under its own value on the bar, which is 678 wide and starts 4 left of the image
def scale_labels(limit, rpm):
    image = Image.new("RGBA", (712, 22))
    step = 1000 if rpm else NM_STEPS[limit]
    values = range(0, limit+1, step)
    face = font(15)
    for value in values:
        text = str(value // 1000 if rpm else value)
        width = face.getlength(text) + len(text) - 1
        x = max(0, value * 678 / limit - 4 - width / 2)
        last = value == values[-1]
        label(image, text, x, 16, 15, 1, RED if rpm and last else SCALE)
    tail = "×1000" if rpm else "NM"
    label(image, tail, x + width + 3, 16, 12, 0, RED if rpm else SCALE)
    return image


def glyphs(width, size):
    face = font(size, "Bold")
    for char in "0123456789− ":
        image = Image.new("RGBA", (width, size))
        ImageDraw.Draw(image).text((width//2, size-4), char, WHITE, font=face, anchor="ms")
        yield image


def captions(text, width):
    for count in range(1, 5):
        image = Image.new("RGBA", (3*width+58, 25))
        label(image, text, (count-1)*width+9, 21, 22, 2)
        yield image


# no panel fill: a filled rectangle shows its edge against iDrive's background
def frame():
    image = Image.new("RGBA", (1024, 374))
    draw = ImageDraw.Draw(image)
    for y in range(16, 356):
        draw.point((730, y), (255, 255, 255, round(255 * (170-abs(186-y)) / 1062)))
    for x, color in zip((18, 56, 94), (LIGHT, BLUE, RED)):
        draw.polygon([(x+2, 6), (x+35, 6), (x+33, 11), (x, 11)], color)
    return image


def background():
    image = frame()
    label(image, "KM/H", 646, 117, 20, 2)
    for name, y, red in (("COOLANT", 73, "117"), ("OIL", 259, "150")):
        label(image, name, 763, y, 18, 3)
        label(image, "°C", 1005, y, 20)
        spread(image, ["40", "90", red], 763, 1020, y+52, 14, 0)
    return image
