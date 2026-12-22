# SPDX-License-Identifier: GPL-3.0-only
# verify the Classic artwork and both layouts with metric and imperial readings
import os
from pathlib import Path
import sys

from PIL import ImageFont

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check, lit, preview, size, spot
from classic_page import MARGIN

BUILD = ROOT / "build/acceleration-timer"
WORDS = ["0", "25", "50", "75", "100", "67", "km/h", "Speed", "0 - 100", "km/h", "s", "Last", "Best",
         "0 - 100", "100 - 200", "80 - 120", "5.3", "14.2", "3.1", "5.1", "13.8", "3.0"]
IDS = [55000, *lit(32), 55077, 55069, 55078, 55070, *([63533] * 6)]


def check_words(state):
    labels = sorted(state.findall("components/label"), key=lambda label: int(label.get("model")))
    metric = ["100", "125", "150", "175", "200", "350", "km/h", "Speed", "100 - 200", "km/h", "s", "Last", "Best",
              "0 - 100", "100 - 200", "80 - 120"] + ["120.0"] * 6
    miles = ["60", "80", "100", "120", "140", "217", "mph", "Speed", "60 - 130", "mph", "s", "Last", "Best",
             "0 - 60", "60 - 130", "\xbc mile"] + ["120.0"] * 6
    font = ImageFont.truetype(os.environ["NBT_FONT"], 36) if os.environ.get("NBT_FONT") else None
    for label, *samples in zip(labels, WORDS, metric, miles, strict=True):
        x, y = spot(label, True)
        width, height = size(label)
        if label.get("model") != "57":
            assert 0 <= x + MARGIN and x + width <= 520 and y + height <= 390, label.attrib
        if font:
            for text in samples:
                assert font.getlength(text) <= width - MARGIN, (label.attrib, text)


def main():
    page = check(BUILD / "page-classic/payload", "AccelerationTimer", range(55000, 55079), len(WORDS))
    state, models, pictures = page
    check_words(state)
    assert len(state.find("components")) == len(IDS) + len(WORDS)
    empty = [55000, *lit(0), 55077, 55077, 55077, 55076, *([63533] * 6)]
    assert [int(models[str(i)].get("imageId")) for i in range(31, 50)] == empty
    glyphs = [pictures[i] for i in range(55066, 55079)]
    assert len({g.tobytes() for g in glyphs}) == len(glyphs)
    assert all(g.size == (44, 60) for g in glyphs) and not pictures[55077].getbbox()
    for split, name in ((False, "full"), (True, "split")):
        preview(*page, IDS, WORDS, split).save(BUILD / f"classic-{name}.png")
    print("Classic Acceleration page verified")


if __name__ == "__main__":
    main()
