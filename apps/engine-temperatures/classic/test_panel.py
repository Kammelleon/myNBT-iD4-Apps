# SPDX-License-Identifier: GPL-3.0-only
# check the temperature page and preview the gauges and split rows
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check, lit, preview, spot

BUILD = ROOT / "build/engine-temperatures"
NAMES = ["Coolant", "Engine oil", "Gearbox", "Charge air"]
WORDS = ["40", "70", "100", "130", "160"] * 3 + ["92", "101", "84"] + ["\xb0C"] * 3 + NAMES + [
    "38 \xb0C", "Engine", "Ready", "", "", "", ""]
LIMITS = ["100", "160", "220", "280", "340"] * 3 + ["-40", "212", ""] + ["\xb0F"] * 3 + NAMES + [
    "", "Engine", "Warming", "", "", "356", "289 \xb0F"]


def main():
    page = check(BUILD / "page-classic/payload", "Temperatures", range(55000, 55066), len(WORDS))
    components = page[0].find("components")
    assert len(components) == 60
    for item in components:
        model = int(item.get("model"))
        x, _ = spot(item, True)
        assert (x > 690) == (model < 58 or 59 <= model <= 73)
    ids = [55000] * 3 + lit(21) + lit(24) + lit(18) + [63533]
    limits = [55000] * 3 + [55065] + lit(0)[1:] + lit(22) + lit(48) + [63533]
    for split, name in ((False, "full"), (True, "split")):
        preview(*page, ids, WORDS, split).save(BUILD / f"classic-{name}.png")
        preview(*page, limits, LIMITS, split).save(BUILD / f"classic-{name}-limits.png")
    print("Classic temperatures verified")


if __name__ == "__main__":
    main()
