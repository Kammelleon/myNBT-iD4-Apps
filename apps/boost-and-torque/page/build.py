# SPDX-License-Identifier: GPL-3.0-only
# build the standalone Boost and Torque page and its installed image models
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from idrive_page import build, build_parser
import styles

APP = HERE.parent
OUTPUT = ROOT / "build/boost-and-torque"


if __name__ == "__main__":
    parser = build_parser(OUTPUT / "page")
    styles.add_argument(parser, APP)
    args = parser.parse_args()
    if args.out.name == "page":
        args.out = args.out.with_name(styles.folder(APP, args.style))
    panel, flag = styles.panel(APP, args.style)
    sources = ["page.cpp", "dial_refresh.cpp", "torque_subscription.cpp", "reports.cpp", "unit_settings.cpp"]
    images = []

    def layout(target):
        images.extend(panel.generate(target))

    build(HERE, "BoostAndTorque", sources, ["Boost", "Boost and Torque"], images, layout,
          args=args, flags=[flag])
