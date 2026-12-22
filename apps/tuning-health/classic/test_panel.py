# SPDX-License-Identifier: GPL-3.0-only
# verify both Health layouts and the fill and tick at each step of the bar
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check, preview
from classic_slider import STEPS

BUILD = ROOT / "build/tuning-health"
ROWS = ["Boost", "Rail", "Lambda"]
SENSORS = ["Charge air", "Engine oil", "Coolant"]
WORDS = ROWS + ["1.21", "181", "0.84", "bar", "bar", "1.25", "190", "0.83", "", "", "", "Target", ""] + SENSORS + [
    "42", "101", "92"] + ["\xb0C"] * 3 + ["", "", ""]
LIMITS = ROWS + ["", "328", "", "psi", "bar", "23", "328", "0.50", "-9.86", "", "9.99", "Target", "MAX"] + SENSORS + [
    "-58", "", ""] + ["\xb0F"] * 3 + ["", "392", "392"]


def sliders(images):
    assert not images[55111].getbbox()
    for i in range(STEPS + 1):
        fill, tick = images[55000 + i], images[55112 + i]
        assert fill.getpixel((1 + i*3, 10))[0] < 100
        if i:
            assert fill.getpixel((i*3, 10))[0] == 214
        assert tick.getbbox() == (i*3, 0, i*3 + 2, 39)
        assert not tick.getpixel((i*3, 20))[3]


def main():
    page = check(BUILD / "page-classic/payload", "TuningHealth", range(55000, 55223), len(WORDS))
    sliders(page[2])
    ids = [55067, 55181, 55100, 55217, 55033, 55144] + [63533] * 9
    limits = [55000, 55198, 55110, 55222, 55110, 55112] + [63533] * 9
    for split, name in ((False, "full"), (True, "split")):
        preview(*page, ids, WORDS, split).save(BUILD / f"classic-{name}.png")
        preview(*page, limits, LIMITS, split).save(BUILD / f"classic-{name}-limits.png")
    print("Classic Health verified")


if __name__ == "__main__":
    main()
