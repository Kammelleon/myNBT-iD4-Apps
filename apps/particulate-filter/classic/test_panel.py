# SPDX-License-Identifier: GPL-3.0-only
# check the list with the filter beside it and preview it with iDrive's own words
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check, preview, spot

BUILD = ROOT / "build/particulate-filter"
NAMES = ["Soot (calc.)", "Exhaust gas", "Pressure drop", "Since last", "Average"]
IDLE = NAMES + ["18.4", "312", "24", "286", "416", "g", "\xb0C", "mbar", "km", "km", "", "", "", "", "", "No regeneration"]
HOT = NAMES + ["11.2", "", "96", "262", "258", "g", "\xb0F", "mbar", "mi", "mi", "1134", "", "", "Regenerating", "> 10:42", ""]


# the picture and its slices at a level of 24, blue from 55001 on and orange from 55037 on
def filter_ids(base, lit):
    return [55000] + [base + 6*i + min(max(lit - 4*i, 0), 5) for i in range(6)] + [63533] * 5


def main():
    page = check(BUILD / "page-classic/payload", "ParticulateFilter", range(55000, 55073), len(IDLE))
    for item in (c for c in page[0].find("components") if c.tag != "button"):
        x, _ = spot(item, True)
        assert (x > 690) == (int(item.get("model")) < 38)
    for split, name in ((False, "full"), (True, "split")):
        preview(*page, filter_ids(55001, 11), IDLE, split).save(BUILD / f"classic-{name}.png")
        preview(*page, filter_ids(55037, 7), HOT, split).save(BUILD / f"classic-regenerating-{name}.png")
    print("Classic particulate filter verified")


if __name__ == "__main__":
    main()
