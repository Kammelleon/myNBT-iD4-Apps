# SPDX-License-Identifier: GPL-3.0-only
# build the standalone Boost and Torque page and its installed image models
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(HERE.parent / "panel"), str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from idrive_page import build
from layout import Panel


if __name__ == "__main__":
    sources = ["page.cpp", "dial_refresh.cpp", "torque_subscription.cpp", "reports.cpp", "unit_settings.cpp"]
    images = []

    def layout(target):
        images.extend(Panel().generate(target))

    build(HERE, "BoostAndTorque", sources, ["Boost", "Boost and Torque"], images, layout)
