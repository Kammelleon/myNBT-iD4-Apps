# SPDX-License-Identifier: GPL-3.0-only
# build the standalone Boost and Torque page and its installed image models
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from idrive_page import build, build_parser

DESIGNS = {"dials": "panel", "bars": "bars"}


if __name__ == "__main__":
    parser = build_parser(ROOT / "build/boost-and-torque/page")
    parser.add_argument("--design", choices=DESIGNS, default="dials")
    args = parser.parse_args()
    if args.design == "bars" and args.out.name == "page":
        args.out = args.out.with_name("page-bars")
    sys.path.insert(0, str(HERE.parent / DESIGNS[args.design]))
    from layout import Panel
    sources = ["page.cpp", "dial_refresh.cpp", "torque_subscription.cpp", "reports.cpp", "unit_settings.cpp"]
    images = []

    def layout(target):
        images.extend(Panel().generate(target))

    build(HERE, "BoostAndTorque", sources, ["Boost", "Boost and Torque"], images, layout,
          args=args, flags=["-DDESIGN_" + args.design.upper()])
