# SPDX-License-Identifier: GPL-3.0-only
# package the Engine temperatures plugin and its painter
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "tools/build"))
from idrive_page import build
sys.path.insert(0, str(HERE.parent / "painter"))
from build_painter import build as build_painter

if __name__ == "__main__":
    build(HERE, "EngineTemperatures", ["page.cpp", "temperature_subscription.cpp", "warmup.cpp",
                                      "display.cpp", "../exchange/exchange.cpp"],
          ["Engine temperatures"], None, programs=build_painter)
