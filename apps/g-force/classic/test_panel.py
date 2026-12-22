# SPDX-License-Identifier: GPL-3.0-only
# verify the built Classic page and draw it with sample readings
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check, preview

BUILD = ROOT / "build/g-force"
NAMES, UNITS = ["Lateral", "Longitudinal", "Throttle", "Steering"], ["g", "g", "%", "\xb0"]
WORDS = [*NAMES, "0.42", "0.50", "64", "35", *UNITS, "0.92", "0.88", "", "0.51", "", "", "1.04", ""]
WIDEST = [*NAMES, "2.00", "2.00", "100", "540", *UNITS, *[""] * 4, *["2.00"] * 4]


def ids(towards, tile, place):
    """the pull in half segments from the right, the tile and the point's place in it"""
    offsets = [(towards - arc * 8 - 4 + 24) % 48 - 24 for arc in range(6)]
    arcs = [55001 + arc * 20 + (offset + 10 if abs(offset) <= 9 else 0) for arc, offset in enumerate(offsets)]
    return [55000, *arcs, *(55122 + place if i == tile else 55121 for i in range(21)), 55411]


def main():
    page = check(BUILD / "page-classic/payload", "GForce", range(55000, 55412), len(WORDS))
    _, _, pictures = page
    assert len({pictures[i].tobytes() for i in range(55122, 55411)}) == 289 and not pictures[55121].getbbox()
    assert all(not pictures[55001 + arc * 20].getbbox() for arc in range(6))
    for texts, state, end in ((WORDS, ids(7, 6, 10 * 17 + 4), ""), (WIDEST, ids(24, 8, 8 * 17 + 6), "-widest")):
        for split, name in ((False, "full"), (True, "split")):
            preview(*page, state, texts, split).save(BUILD / f"classic-{name}{end}.png")
    print("Classic G-Force page verified")


if __name__ == "__main__":
    main()
