# SPDX-License-Identifier: GPL-3.0-only
"""Build the Engine temperatures plugin and resource archives."""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "tools" / "build"))
from idrive_page import build
from bar_images import frames
from page_layout import TEXTS


if __name__ == "__main__":
    build(HERE, "EngineTemperatures", ["page.cpp", "temperature_subscription.cpp",
          "warmup.cpp", "warmup_display.cpp"],
          TEXTS, frames())
