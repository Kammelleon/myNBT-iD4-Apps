# SPDX-License-Identifier: GPL-3.0-only
# verify the built Classic layout, its default state and every installed image
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from dial import BLADES, SECTORS, Dial
from layout_check import check_places, position
from slanted import MARGIN, cell, m_color

PAYLOAD = ROOT / "build/boost-sport/page-gauges/payload"
STATES = BLADES + 2
FULL_ONLY = {31, *range(66, 71)}
# the page's blank() with the scales to 8000 rpm and 700 Nm: the page sends only what differs from it
EMPTY = {31: 55000, 32: 55004, 49: 55102, 50: 55107, 51: 55120}
EMPTY |= {first + sector: 55010 + sector*STATES for first in (33, 41) for sector in range(SECTORS)}
for first, base, cells in ((52, 55130, 4), (59, 55130, 4), (66, 55145, 3), (71, 55160, 3), (76, 55175, 3), (81, 55175, 3)):
    EMPTY |= {first + i: base+11 for i in range(2*cells - 1)}
    EMPTY[first + (5 if cells == 4 else 1)] = base+10


def check_layout(images):
    tree = ET.parse(PAYLOAD / "BoostSport.xml")
    nodes = tree.findall(".//*[@id]")
    ids = [node.get("id") for node in nodes if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    assert not tree.findall(".//raImageModel")
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    states = tree.findall(".//toolbarHmiState")
    assert [len(s.findall("components/image")) for s in states] == [55]
    assert [b.get("action") for b in states[0].findall("toolbarComponents/button")] == ["21"]
    assert states[0].find(".//button[@action='21']").get("imageModel") == "30"
    assert models == EMPTY and set(models) == set(range(31, 86))
    assert check_places(tree, models, images) == set(models) - FULL_ONLY
    nodes = {int(node.get("model")): node for node in tree.findall(".//image")}
    # drawn first, or a backdrop would cover the lit blades
    assert list(nodes)[:2] == [31, 32]
    return nodes


# both dials in both layouts: sectors where the ring has them, and one pattern for all of them
def check_rings(nodes, images):
    dial = Dial(320)
    for layout, lefts in (("0", (2, 700)), ("1", (0, 368))):
        for first, left in zip((33, 41), lefts):
            for sector in range(SECTORS):
                box = dial.box(sector)
                node = nodes[first+sector]
                assert position(node, "20", layout) == left + box[0] + 4
                assert position(node, "21", layout) == 26 + box[1] + 8
    for sector in range(SECTORS):
        shown = [images[55010 + sector*STATES + state] for state in range(STATES)]
        assert len({image.size for image in shown}) == 1 and shown[0].getbbox() is None
        left, top, _, _ = dial.box(sector)
        for state in range(1, STATES):
            for i in range(BLADES):
                points = dial.blade(sector*BLADES + i)
                x, y = (round(sum(axis) / 16) for axis in zip(*points))
                r, g, b, a = shown[state].getpixel((x-left, y-top))
                if state <= BLADES and i == state-1:
                    assert min(r, g, b) > 225 and a > 240, (sector, state, i)
                elif i < state:
                    color = m_color((sector*BLADES + i) / (SECTORS*BLADES - 1))
                    assert a > 240 and max(abs(p-q) for p, q in zip((r, g, b), color)) < 48, (sector, state, i)
                else:
                    assert a < 160, (sector, state, i)


# both rows of a number share their middle, and a cell is as wide as the page's digits
def check_numbers(nodes, images):
    for first, base, cells, size, layouts in ((52, 55130, 4, 70, "01"), (59, 55130, 4, 70, "01"), (66, 55145, 3, 132, "0"),
                                              (71, 55160, 3, 54, "1"), (76, 55175, 3, 50, "01"), (81, 55175, 3, 50, "01")):
        glyphs = [images[base+i] for i in range(12)]
        assert all(glyph.getbbox() for glyph in glyphs[:11]) and not glyphs[11].getbbox()
        assert {glyph.width for glyph in glyphs} == {cell(size) + 2*MARGIN}
        for layout in layouts:
            rows = [[position(nodes[first + row*cells + i], "20", layout) for i in range(cells-row)] for row in (0, 1)]
            assert abs((rows[0][0] + rows[0][-1]) - (rows[1][0] + rows[1][-1])) <= 2
            assert all(b - a in (cell(size), cell(size)+1, cell(size)-1) for row in rows for a, b in zip(row, row[1:]))


def main():
    archive = PAYLOAD / "BoostSport_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert len(db.namelist()) == 154 and db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))).convert("RGBA") for n in db.namelist()}
    nodes = check_layout(images)
    check_rings(nodes, images)
    check_numbers(nodes, images)
    # one backdrop per mix of units and one set of numbers per scale, all of one size
    for first, count in ((55000, 4), (55004, 4), (55100, 20), (55120, 2)):
        group = [images[first+i] for i in range(count)]
        assert len({image.size for image in group}) == 1 and len({image.tobytes() for image in group}) == count
    # a filled edge would show against iDrive's background
    for image, width in ((images[55000], 1024), (images[55004], 690)):
        alpha = image.getchannel("A")
        assert image.size == (width, 374) and alpha.histogram()[0] > 0.8 * width * 374
        assert not any(alpha.crop(box).getbbox() for box in ((0, 0, width, 4), (0, 370, width, 374)))
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
