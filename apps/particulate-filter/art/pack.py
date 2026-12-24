# SPDX-License-Identifier: GPL-3.0-only
# the output of filter.rs as the pictures in this folder: python pack.py <file> <width> <height>
from pathlib import Path
import sys

from PIL import Image

HERE = Path(__file__).resolve().parent
data, size = Path(sys.argv[1]).read_bytes(), (int(sys.argv[2]), int(sys.argv[3]))
red, green, blue, cover, glow, place = (Image.frombytes("L", size, data[i::6]) for i in range(6))
box = cover.getbbox()
# the open part of the filter from 1 to 255, 0 where nothing glows
seen = place.histogram(glow.point(lambda v: 255 if v > 20 else 0))
low, high = min(i for i, n in enumerate(seen) if n), max(i for i, n in enumerate(seen) if n)
place = place.point([max(1, min(255, round(1 + 254 * (i - low) / (high - low)))) if i else 0 for i in range(256)])
filter_picture = Image.merge("RGBA", (red, green, blue, cover)).crop(box)
filter_picture.quantize(128, method=Image.Quantize.FASTOCTREE).convert("RGBA").save(HERE / "filter.png", optimize=True)
Image.merge("LA", (place, glow)).crop(box).save(HERE / "glow.png", optimize=True)
