# SPDX-License-Identifier: GPL-3.0-only
# composite the host-rendered temperature PNGs on the Boost Sport backdrop
from pathlib import Path
import argparse
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "platform/picture"))
from style import FONTS

STATES = ("", "-cold", "-hot", "-unavailable", "-transmission")


def label_backdrop(backdrop):
    left, right = 175, 340
    for y in range(12, 45):
        start, end = backdrop.getpixel((left, y)), backdrop.getpixel((right, y))
        for x in range(left + 1, right):
            t = (x - left) / (right - left)
            backdrop.putpixel((x, y), tuple(round(a + (b - a) * t) for a, b in zip(start, end)))
    face = ImageFont.truetype(str(FONTS / "segoeui.ttf"), 30)
    ImageDraw.Draw(backdrop).text((177, 12), "Engine temperatures", font=face, fill=(255, 219, 161))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--backdrop", type=Path, default=ROOT / "build/backdrop.png")
    parser.add_argument("--frames", type=Path, default=ROOT / "build/engine-temperatures/previews/out")
    args = parser.parse_args()
    with Image.open(args.backdrop) as source:
        backdrop = source.convert("RGBA")
    if backdrop.size != (1280, 480):
        raise ValueError("the Boost Sport backdrop must be 1280 by 480")
    label_backdrop(backdrop)
    for state in STATES:
        name = f"engine-temperatures{state}.png"
        result = backdrop.copy()
        with Image.open(args.frames / name) as panel:
            if panel.mode != "RGBA" or panel.size != (1024, 374):
                raise ValueError(f"{name} must be 1024 ? 374 RGBA")
            result.alpha_composite(panel, (128, 80))
        result.convert("RGB").save(ROOT / "docs/images" / name)


if __name__ == "__main__":
    main()
