# SPDX-License-Identifier: GPL-3.0-only
# rasterize slanted numerals, labels and segmented bars for the Sport page
from pathlib import Path
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "platform/picture"))
from style import FONTS, GRAY, WHITE, digit, label, strip


def background():
    image = Image.new("RGBA", (1100, 390))
    label(image, "rpm", 335, 72, 23)
    label(image, "km/h", 642, 90, 22)
    label(image, "Nm", 219, 262, 28)
    rule = ImageDraw.Draw(image)
    rule.line((755, 10, 755, 379), (145, 157, 174, 132))
    rule.line((785, 195, 1070, 195), (145, 157, 174, 106))
    return image


def degrees(size):
    image = Image.new("RGBA", (50, 56))
    label(image, "°C", 25, 36, 28, WHITE, .5)
    return image.resize(size, Image.Resampling.LANCZOS)


RPM_LIMITS = (6000, 7000, 8000, 9000)
NM_STEPS = {500: 100, 600: 150, 640: 160, 700: 175, 750: 150, 800: 200, 900: 150, 1000: 200}


def scale_labels(limit, rpm, size):
    image = Image.new("RGBA", (728, 22))
    step = 1000 if rpm else NM_STEPS[limit]
    for value in range(0, limit + 1, step):
        text = str(value // 1000 if rpm else value)
        label(image, text, 14 + 693 * value / limit, 11, 16, GRAY, .5, "segoeuii.ttf")
    label(image, "×1000" if rpm else "Nm", 666, 11, 14, GRAY, .5, "segoeuii.ttf")
    mask = image.getchannel("A")
    return mask.resize(size, Image.Resampling.LANCZOS)
