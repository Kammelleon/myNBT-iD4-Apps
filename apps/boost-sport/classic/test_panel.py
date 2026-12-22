# SPDX-License-Identifier: GPL-3.0-only
# verify the built Classic page and draw it with sample readings
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check, preview
from classic_gauge import SECTORS, STEPS

BUILD = ROOT / "build/boost-sport"
STATES = STEPS + 2
WORDS = ["0", "2", "4", "6", "8", "0", "200", "400", "600", "800", "4600", "480", "rpm", "Nm", "Engine speed", "Torque",
         "Speed", "Coolant", "Oil", "118", "92", "", "km/h", "\xb0C", "\xb0C", "", "152"]


def lit(level):
    return [55001 + sector * STATES + min(max(level - sector * STEPS, 0), STEPS + 1) for sector in range(SECTORS)]


def main():
    page = check(BUILD / "page-classic/payload", "BoostSport", range(55000, 55066), len(WORDS))
    ids = [55000, 55000, *lit(28), *lit(29), 63533, 63533]
    for split, name in ((False, "full"), (True, "split")):
        preview(*page, ids, WORDS, split).save(BUILD / f"classic-{name}.png")
    print("Classic page verified")


if __name__ == "__main__":
    main()
