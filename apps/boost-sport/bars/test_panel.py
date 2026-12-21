# SPDX-License-Identifier: GPL-3.0-only
# verify the built design with two bars, its default state and every installed image
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from band import Band
from dial import BLADES, SECTORS
from layout_check import check_places, position
from slanted import m_color

BUILD = ROOT / "build/boost-sport"
PAYLOAD = BUILD / "page-bars/payload"
STATES = BLADES + 2
FULL_ONLY = {31, *range(61, 66)}
# the page's blank() with the scales to 8000 rpm and 700 Nm: the page sends only what differs from it
EMPTY = {31: 55000, 32: 55002, 49: 55102, 50: 55107, 55: 55142, 60: 55146, 69: 55004, 73: 55192, 77: 55192}
EMPTY |= {first + sector: 55010 + sector*STATES for first in (33, 41) for sector in range(SECTORS)}
for first, base, cells, dash in ((51, 55130, 4, 0), (56, 55130, 4, 0), (61, 55160, 5, 1), (66, 55130, 3, 0),
                                 (70, 55180, 3, 0), (74, 55180, 3, 0)):
    EMPTY |= {first + i: base + (10 if i == dash else 11) for i in range(cells)}


def check_layout(images):
    tree = ET.parse(PAYLOAD / "BoostSport.xml")
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892 and models == EMPTY and set(models) == set(range(31, 78))
    assert check_places(tree, models, images) == set(models) - FULL_ONLY
    nodes = {int(node.get("model")): node for node in tree.findall(".//image")}
    assert list(nodes)[:2] == [31, 32]
    return nodes


def check_bars(nodes, images):
    bar = Band(676, 30)
    for sector in range(SECTORS):
        left = bar.box(sector)[0]
        for first, top in ((33, 100), (41, 286)):
            for layout in "01":
                assert position(nodes[first+sector], "20", layout) == 4 + left + 4
                assert position(nodes[first+sector], "21", layout) == top + 8
        shown = [images[55010 + sector*STATES + state] for state in range(STATES)]
        assert len({image.size for image in shown}) == 1 and shown[0].getbbox() is None
        for state in range(1, STATES):
            for i in range(BLADES):
                x = round(sum(p[0] for p in bar.blade(sector*BLADES + i)) / 16) - left
                r, g, b, a = shown[state].getpixel((x, 15))
                if state <= BLADES and i == state-1:
                    assert min(r, g, b) > 225 and a > 240, (sector, state, i)
                elif i < state:
                    color = m_color((sector*BLADES + i) / (SECTORS*BLADES - 1))
                    assert a > 240 and max(abs(p-q) for p, q in zip((r, g, b), color)) < 48, (sector, state, i)
                else:
                    assert a == 0, (sector, state, i)


# the sample of the display test, from installed images only
def preview(nodes, images, layout):
    shown = dict(EMPTY)
    for first, lit in ((33, 38), (41, 36)):
        shown |= {first + s: 55010 + s*STATES + min(max(lit - s*BLADES, 0), BLADES + 1) for s in range(SECTORS)}
    for first, base, text in ((51, 55130, "6399"), (56, 55130, "520 "), (61, 55160, "123  "), (66, 55130, "321"),
                              (70, 55180, "95 "), (74, 55180, "105")):
        shown |= {first + i: base + (11 if c == " " else int(c)) for i, c in enumerate(text)}
    shown |= {55: 55145, 60: 55148, 73: 55193, 77: 55194}
    page = Image.new("RGBA", (1024, 374), "black")
    for model, node in nodes.items():
        x, y = position(node, "20", layout), position(node, "21", layout)
        if x < 2000:
            page.alpha_composite(images[shown[model]], (x-4, y-8))
    return page if layout == "0" else page.crop((0, 0, 690, 374))


def main():
    archive = PAYLOAD / "BoostSport_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))).convert("RGBA") for n in db.namelist()}
    nodes = check_layout(images)
    check_bars(nodes, images)
    for first, count in ((55000, 2), (55002, 2), (55100, 20), (55142, 4), (55146, 8), (55192, 6)):
        group = [images[first+i] for i in range(count)]
        assert len({image.size for image in group}) == 1 and len({image.tobytes() for image in group}) == count
    preview(nodes, images, "0").save(BUILD / "bars-full.png")
    preview(nodes, images, "1").save(BUILD / "bars-split.png")
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
