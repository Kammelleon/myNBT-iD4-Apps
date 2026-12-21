# SPDX-License-Identifier: GPL-3.0-only
# build the factory gauges or the two blade bars with the same reader and page lifecycle
import argparse
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from idrive_page import build
from page_layout import SPLIT_SIZE, TEXTS

SOURCES = ["page.cpp", "dial_refresh.cpp", "torque_subscription.cpp", "reports.cpp", "unit_settings.cpp"]


def main():
    parser = argparse.ArgumentParser(add_help=False)
    parser.add_argument("--design", choices=("classic", "bars"), default="classic")
    args, rest = parser.parse_known_args()
    if args.design == "bars":
        sys.path[:0] = [str(HERE.parent / "bars"), str(ROOT / "platform/sport-page/panel")]
        from package_bars import package
        package(HERE, SOURCES, TEXTS, rest)
        return
    from dial_images import draw_frame
    sys.argv[1:] = rest
    frames = [(55000 + step, draw_frame(step)) for step in range(41)]
    frames += [(55100 + step, draw_frame(step, SPLIT_SIZE)) for step in range(41)]
    build(HERE, "BoostAndTorque", SOURCES, TEXTS, frames)


if __name__ == "__main__":
    main()
