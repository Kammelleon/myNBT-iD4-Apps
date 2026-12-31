# SPDX-License-Identifier: GPL-3.0-only
# verify installed images, default models and both Classic layouts
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from dial import BLADES, Dial
from layout_check import check_places, position
from slanted import FINE
from band import Band
from panel_preview import blades, previews

PAYLOAD = ROOT / "build/engine-temperatures/page-gauges/payload"
NAME = "Temperatures"
FULL_ONLY = {200, *range(235, 242), *range(246, 250)}
EMPTY = {200: 55000, 201: 55002, 245: 55168}
for first in (202, 208, 214):
    EMPTY.update({first+i: 55004+i*8 for i in range(6)})
for first in (220, 225, 230):
    EMPTY.update({first+i: 55094 if i == 1 else 55095 for i in range(5)})
EMPTY.update({235+i: 55052+i*8 for i in range(4)})
EMPTY[249] = 55172
for first, base, cells in ((239, 55120, 3), (242, 55144, 3), (246, 55144, 3)):
    EMPTY.update({first+i: base+(11 if i else 10) for i in range(cells)})


def check_layout(images):
    tree = ET.parse(PAYLOAD / (NAME + ".xml"))
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    states = tree.findall(".//toolbarHmiState")
    assert [len(s.findall("components/image")) for s in states] == [len(EMPTY)]
    assert [b.get("action") for b in states[0].findall("toolbarComponents/button")] == ["21"]
    assert states[0].find(".//button[@action='21']").get("imageModel") == "30"
    assert models == EMPTY
    assert check_places(tree, models, images) == set(models) - FULL_ONLY
    nodes = {int(node.get("model")): node for node in tree.findall(".//image")}
    assert list(nodes)[:2] == list(EMPTY)[:2]
    return nodes


def check_blades(images, shape, base):
    for sector in range(shape.sectors):
        left, top, right, bottom = shape.box(sector)
        for state in range(BLADES+2):
            tile = images[base + sector*(BLADES+2) + state]
            assert tile.size == (right-left, bottom-top)
            assert bool(tile.getbbox()) == bool(state)
            for i in range(BLADES):
                index = sector*BLADES+i
                x, y = (round(sum(axis) / (4*FINE)) for axis in zip(*shape.blade(index)))
                r, g, b, a = tile.getpixel((x-left, y-top))
                if i == state-1:
                    assert min(r, g, b, a) > 225
                elif i < state:
                    color = shape.color(index / (shape.count-1))
                    assert a > 230 and max(abs(p-q) for p, q in zip((r, g, b), color)) < 48
                else:
                    assert a < 160


def check_images(nodes, images):
    assert set(images) == set(range(55000, 55174))
    dial = Dial(230, sectors=6)
    check_blades(images, dial, 55004)
    check_blades(images, Band(250, 13, sectors=4), 55052)
    for layout, pitch, base, width in (("0", 240, 55000, 1024), ("1", 230, 55002, 690)):
        for i in range(18):
            node = nodes[202+i]
            left, top, _, _ = dial.box(i%6)
            assert position(node, "20", layout) == 4 + pitch*(i//6) + left
            assert position(node, "21", layout) == 72 + top
        assert images[base].size == images[base+1].size == (width, 374)
        assert images[base].tobytes() != images[base+1].tobytes()
    for base in range(55084, 55168, 12):
        assert len({images[base+i].tobytes() for i in range(12)}) == 12
        assert not images[base+11].getbbox()
    assert all(images[i].getbbox() for i in range(55168, 55172))


def main():
    archive = PAYLOAD / (NAME + "_ALL_Images.zip")
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
        assert len(images) == len(db.namelist()) and all(im.mode == "RGBA" for im in images.values())
    nodes = check_layout(images)
    check_images(nodes, images)
    shown = EMPTY | {221: 55095, 223: 55093, 224: 55090, 225: 55085, 226: 55084, 227: 55092,
                     231: 55095, 233: 55092, 234: 55088, 239: 55128, 240: 55123, 242: 55152, 243: 55147, 245: 55170,
                     246: 55149, 247: 55147}
    for model, lit in ((202, 17), (208, 20), (214, 13)):
        blades(shown, model, 55004, 6, lit)
    blades(shown, 235, 55052, 4, 10)
    previews(PAYLOAD.parents[1], nodes, images, shown)
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
