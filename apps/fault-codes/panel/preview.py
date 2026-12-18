# SPDX-License-Identifier: GPL-3.0-only
# draw every screen of the page from its own images: the page code picks the image of each cell, as on the car
# PREVIEW_CXXFLAGS adds compiler flags for the host (a Mac needs a stub for pthread_condattr_setclock)
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build"), str(Path(__file__).parent)]
from layout import Panel, FULL_BACKDROP, INDEX, SPLIT_BACKDROP
from draw import font

CAPTIONS = {
    "reading": "Opening: nothing has answered yet",
    "reading-one-in": "The engine has answered, the others have not",
    "faults": "Overview: faults found",
    "no-faults": "Overview: no faults in any unit",
    "no-answer": "Overview: no unit answered",
    "some-answered": "Overview: one unit did not answer",
    "choose-dme": "The knob on DME's button lights it; a press opens it",
    "choose-egs": "Turned on to EGS, which has no faults",
    "fault-1": "DME fault 1 of 3: long title, start",
    "fault-1-scrolled": "DME fault 1 of 3: the title has scrolled",
    "fault-2": "DME fault 2 of 3",
    "fault-3-no-title": "DME fault 3 of 3: a code with no title",
    "dsc-fault": "DSC fault 1 of 1; a press returns to the overview",
}
SIZES = {False: (1024, 374), True: (690, 374)}


def scenes():
    source = ROOT / "apps/fault-codes/page/preview_ids.cpp"
    with tempfile.TemporaryDirectory() as folder:
        binary = Path(folder) / "ids"
        flags = shlex.split(os.environ.get("PREVIEW_CXXFLAGS", ""))
        subprocess.run(["g++", "-std=c++11", "-pthread", "-I" + str(ROOT), *flags, str(source), "-o", str(binary)],
                       check=True)
        lines = subprocess.run([str(binary)], check=True, capture_output=True, text=True).stdout.splitlines()
    return [(words[0], [int(word) for word in words[1:]]) for words in map(str.split, lines)]


def screen(panel, ids, split):
    page = Image.new("RGBA", SIZES[split], "#222831")
    first = INDEX - 1
    backdrop = ids[SPLIT_BACKDROP - first] if split else ids[FULL_BACKDROP - first]
    page.alpha_composite(panel.images[backdrop])
    for model in range(INDEX, SPLIT_BACKDROP):
        _, places = panel.spots[model]
        x, y = places.get(split, places[False])
        page.alpha_composite(panel.images[ids[model - first]], (x - 4, y - 8))
    return page


def sheet(panel, shown, split):
    width, height = SIZES[split]
    columns, caption = 2, 34
    rows = (len(shown) + columns - 1) // columns
    out = Image.new("RGB", (columns * (width + 24) + 24, rows * (height + caption + 24) + 24), "#101419")
    draw = ImageDraw.Draw(out)
    for index, (name, ids) in enumerate(shown):
        x = 24 + index % columns * (width + 24)
        y = 24 + index // columns * (height + caption + 24)
        draw.text((x, y), CAPTIONS[name], "#c9d1d9", font=font(22))
        out.paste(screen(panel, ids, split).convert("RGB"), (x, y + caption))
    return out


def main():
    panel = Panel()
    with tempfile.TemporaryDirectory() as folder:
        list(panel.generate(Path(folder) / "FaultCodes.xml"))
    shown = scenes()
    assert [name for name, _ in shown] == list(CAPTIONS)
    images = ROOT / "docs/images"
    hero = dict(shown)["faults"]
    preview = Image.new("RGB", (1280, 480), "#222831")
    preview.paste(screen(panel, hero, False).convert("RGB").resize((1280, 468), Image.Resampling.LANCZOS), (0, 6))
    preview.save(images / "fault-codes.png", optimize=True)
    sheet(panel, shown, False).save(images / "fault-codes-screens.png", optimize=True)
    sheet(panel, shown, True).save(images / "fault-codes-screens-split.png", optimize=True)


if __name__ == "__main__":
    main()
