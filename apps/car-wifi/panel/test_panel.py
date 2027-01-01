# SPDX-License-Identifier: GPL-3.0-only
# verify the built page and draw it with a sample network; usage: test_panel.py [payload folder]
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from PIL import Image

from classic_check import check, preview

WORDS = ["Name", "Password", "Address", "Wi-Fi", "BMW 12345", "abcd2345efgh6789", "192.168.105.1:8000", "On"]


def main():
    payload = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "build/car-wifi/page/payload"
    page = check(payload, "CarWifi", [55000], len(WORDS))
    # the page draws the code itself, so a white square stands for it
    page[2]["code"] = Image.new("RGBA", (296, 296), "white")
    for split, name in ((False, "full"), (True, "split")):
        preview(*page, [55000, "code"], WORDS, split).save(payload.parent / f"car-wifi-{name}.png")
    print("Car Wi-Fi page verified")


if __name__ == "__main__":
    main()
