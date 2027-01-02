# SPDX-License-Identifier: GPL-3.0-only
# check both layouts of the gauge and its rows and preview them in metric and imperial units
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check, lit, preview

BUILD = ROOT / "build/oil-pressure"
NAMES = ["Lowest", "Highest", "Engine oil", "Engine speed"]
BAR = ["0", "2", "4", "6", "8", "3.6", "bar", *NAMES, "1.8", "4.4", "93", "2500", "bar", "bar", "\xb0C", "rpm", "",
       "Target", "6.0", "bar"]
PSI = ["0", "30", "60", "90", "120", "0", "psi", *NAMES, "-", "-", "199", "0", "psi", "psi", "\xb0F", "rpm", "Engine off",
       "Target", "-", "psi"]


# the images of the target's models with this segment of the sixteen in red
def aim(segment):
    return [55066 + 3 * i + (segment % 2 + 1 if segment is not None and segment // 2 == i else 0) for i in range(8)]


def main():
    page = check(BUILD / "page-classic/payload", "OilPressure", range(55000, 55090), len(BAR))
    for split, name in ((False, "full"), (True, "split")):
        preview(*page, [55000, *lit(22), *[63533] * 4, *aim(11)], BAR, split).save(BUILD / f"classic-{name}.png")
        preview(*page, [55000, 55065, *lit(0)[1:], *[63533] * 4, *aim(None)], PSI, split).save(BUILD / f"classic-off-{name}.png")
    print("Classic oil pressure verified")


if __name__ == "__main__":
    main()
