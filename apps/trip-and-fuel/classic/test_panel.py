# SPDX-License-Identifier: GPL-3.0-only
# verify the built Classic page and draw it with sample readings
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check, lit, preview

BUILD = ROOT / "build/trip-and-fuel"
METRIC = ["0", "5", "10", "15", "20", "0", "20", "40", "60", "80", "7.4", "46", "l/100 km", "l", "Consumption", "Fuel",
          "Range", "Average", "Trip", "426", "10.8", "187", "km", "l/100", "km", ""]
WIDEST = ["0", "20", "40", "60", "80", "0", "5", "10", "15", "20", "999", "22", "mpg", "gal", "Consumption", "Fuel",
          "Range", "Average", "Trip", "1864", "99.9", "621371", "mi", "l/100", "mi", ""]


def main():
    page = check(BUILD / "page-classic/payload", "TripAndFuel", range(55000, 55066), len(METRIC))
    low = [*METRIC[:11], "", *METRIC[12:25], "10"]
    for texts, rate, tank, end in ((METRIC, 18, 28, ""), (WIDEST, 48, 48, "-widest"), (low, 18, 6, "-low")):
        ids = [55000, 55000, *lit(rate), *lit(tank), 63533, 63533]
        for split, name in ((False, "full"), (True, "split")):
            preview(*page, ids, texts, split).save(BUILD / f"classic-{name}{end}.png")
    print("Classic Trip and Fuel page verified")


if __name__ == "__main__":
    main()
