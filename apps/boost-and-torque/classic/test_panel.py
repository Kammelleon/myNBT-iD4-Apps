# SPDX-License-Identifier: GPL-3.0-only
# verify the packaged gauges and draw the full and split Classic pages
import os
from pathlib import Path
import sys

from PIL import ImageFont

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import MARGIN, check, lit, preview, size, spot

BUILD = ROOT / "build/boost-and-torque"
WORDS = ["0", "0.5", "1", "1.5", "2", "0", "200", "400", "600", "800", "1.28", "520", "bar", "Nm", "Boost", "Torque"]
IMPERIAL = ["0", "8", "16", "24", "32", "0", "150", "300", "450", "600", "-37.1", "1475", "psi", "lb-ft",
            "Boost", "Torque"]


def pair(base, boost, torque):
    return [base, base, *lit(boost, base), *lit(torque, base)]


def check_words(page, split, words):
    font = ImageFont.truetype(os.environ["NBT_FONT"], 36)
    boxes = []
    for node in page.findall("components/label"):
        x, y = spot(node, split)
        width, height = size(node)
        text = words[int(node.get("model")) - 67]
        assert font.getlength(text) <= width - MARGIN
        left, top, right, bottom = font.getbbox(text, anchor="mm")
        x += (width + MARGIN) // 2
        y += height // 2
        assert 0 <= x + left < x + right <= (520 if split else 1024)
        for l, t, r, b in boxes:
            assert x + left >= r or x + right <= l or y + top >= b or y + bottom <= t, text
        boxes.append((x + left, y + top, x + right, y + bottom))


def main():
    payload = BUILD / "page-classic/payload"
    assert (payload / "BoostAndTorque_ALL_Images.zip").stat().st_size < 900000
    images = [*range(55000, 55066), *range(55100, 55166)]
    page, models, pictures = check(payload, "BoostAndTorque", images, len(WORDS))
    assert page.get("text") == "Boost and Torque" and len(page.find("components")) == 52
    for model, image in enumerate(pair(55000, 0, 0) + pair(55100, 0, 0), 31):
        assert int(models[str(model)].get("imageId")) == image
    ids = pair(55000, 31, 31) + pair(55100, 31, 31)
    for split, name in ((False, "full"), (True, "split")):
        for node in page.findall("components/image"):
            x = spot(node, split)[0]
            assert (x < 1024) == (split == (int(node.get("model")) >= 49))
            if split and x < 1024:
                assert x + size(node)[0] <= 520
        if os.environ.get("NBT_FONT"):
            for words in (WORDS, IMPERIAL, WORDS[:10] + ["-2.56", "2000"] + WORDS[12:]):
                check_words(page, split, words)
        preview(page, models, pictures, ids, WORDS, split).save(BUILD / f"classic-{name}.png")
    print("Classic page verified")


if __name__ == "__main__":
    main()
