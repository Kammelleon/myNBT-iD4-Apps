# SPDX-License-Identifier: GPL-3.0-only
# check the installed images and models and compose both layouts with sample readings
from pathlib import Path
import sys

HERE = Path(__file__).resolve()
sys.path[:0] = [str(HERE.parents[1] / "art"), str(HERE.parents[3] / "platform/sport-page/panel"),
                str(HERE.parents[3] / "tools/build")]
from panel_check import PanelCheck

if __name__ == "__main__":
    PanelCheck("page-gauges", 56400).previews("gauges")
