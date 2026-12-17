# SPDX-License-Identifier: GPL-3.0-only
# build the fault memory page and its native iDrive resources
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "tools" / "build"))
from idrive_page import build
from page_layout import TEXTS, write


if __name__ == "__main__":
    build(HERE, "FaultCodes", ["entry.cpp", "page.cpp", "draw.cpp", "screen_calls.cpp", "operations.cpp",
                              "records.cpp", "reader.cpp", "subscriptions.cpp", "timers.cpp"], TEXTS, (), layout=write)
