# SPDX-License-Identifier: GPL-3.0-only
# checks the page's description and draws it, without the QNX tools. NBT_FONT names a font; the car uses its own.
# usage: python -B apps/injectors/classic/preview.py <folder>
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(HERE), str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check, preview
from idrive_page import build_images
from layout import LEAST, MOST, STEPS, Panel

FIXED = ["Cylinder", "mg/stroke", "Battery", "Charge", "Speed", "Coolant"]
UNITS = ["V", "%", "rpm", "°C"]
NO_BAR = 55243


# a cylinder without a reading is None; fewer than six stand in the middle
def shown(corrections, values, state):
    bars, white, orange, names = [], [], [], []
    before = (6 - len(corrections)) // 2
    for place in range(6):
        if not before <= place < before + len(corrections):
            bars.append(NO_BAR)
            for words in (white, orange, names):
                words.append("")
            continue
        c = corrections[place - before]
        names.append(str(place - before + 1))
        text = "-" if c is None else f"{c:.2f}"
        beyond = c is not None and not LEAST <= c * 10 <= MOST
        step = 0 if c is None else STEPS + max(-STEPS, min(STEPS, round(c * 10)))
        bars.append(55000 if c is None else (55122 if beyond else 55001) + step)
        white.append("" if beyond else text)
        orange.append(text if beyond else "")
    return bars + [63533] * 4, white + orange + names + FIXED + values + UNITS + [state]


def main():
    folder = Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    build_images(folder / "Injectors_ALL_Images.zip", Panel().generate(folder / "Injectors.xml"))
    page = check(folder, "Injectors", range(55000, NO_BAR + 1), 33)
    samples = {"idle": shown((.34, -.82, 1.18, -1.36, .64, -.45), ["14.10", "86", "820", "88"], ""),
               "limit": shown((.34, -.82, 2.46, -5.42, 1.64, -.45), ["14.10", "86", "820", "88"], "Check injector"),
               "four": shown((.34, -.82, 1.18, -.7), ["14.10", "86", "820", "88"], ""),
               "engine-off": shown((None,) * 6, ["12.45", "86", "0", "34"], "Engine off")}
    for name, (ids, texts) in samples.items():
        for split in (False, True):
            preview(*page, ids, texts, split).save(folder / f"{name}-{'split' if split else 'full'}.png")
    print("Description verified, preview in", folder)


if __name__ == "__main__":
    main()
