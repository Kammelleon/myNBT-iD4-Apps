# SPDX-License-Identifier: GPL-3.0-only
# composite the C-rendered panels on the factory frame
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[4]


def main():
    with Image.open(ROOT / "build/backdrop.png") as original:
        frame = original.convert("RGBA")
    assert frame.size == (1280, 480)
    for state in ("ready", "running", "done", "aborted"):
        name = f"boost-sport-acceleration-{state}.png"
        with Image.open(ROOT / "build" / name) as panel:
            assert panel.mode == "RGBA" and panel.size == (1024, 374)
            preview = frame.copy()
            preview.alpha_composite(panel, (128, 80))
        preview.convert("RGB").save(ROOT / "docs/images" / name, optimize=True)


if __name__ == "__main__":
    main()
