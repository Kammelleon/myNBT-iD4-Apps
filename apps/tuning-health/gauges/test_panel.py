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
from panel_preview import blades, previews
from dial import BLADES, Dial
from layout_check import check_places, position
from slanted import FINE
from dial import START, SWEEP
from slanted import RED, cool

PAYLOAD = ROOT / "build/tuning-health/page-gauges/payload"
NAME = "TuningHealth"
FULL_ONLY = {31, *range(69, 81)}
EMPTY = {31: 55000, 32: 55004, 81: 55092, 82: 55111}
for first in (33, 39, 45):
    EMPTY.update({first+i: 55006+i*8 for i in range(6)})
for i in range(3):
    EMPTY[51+i] = 55054
    EMPTY.update(enumerate((55111, 55110, 55111), 54+3*i))
    EMPTY.update(enumerate((55650, 55651, 55651, 55600), 69+4*i))
for i in range(3):
    EMPTY.update(enumerate((55210, 55242), 63+2*i))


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
    ranges = [(55000, 94), (55380, 6), (55100, 53), (55200, 174), (55600, 38), (55640, 30), (55700, 53)]
    assert set(images) == {base+i for base, count in ranges for i in range(count)}
    dial = Dial(230, sectors=6, color=cool)
    check_blades(images, dial, 55006)
    assert not images[55054].getbbox()
    for step in range(37):
        marker = images[55055+step]
        x, y = dial.at(dial.outer-2, START - SWEEP*step/36)
        pixel = marker.getpixel((round(x/FINE), round(y/FINE)))
        assert marker.size == (230, 230) and max(abs(a-b) for a, b in zip(pixel, (*RED, 255))) <= 6
    for layout, pitch, base, count in (("0", 240, 55000, 4), ("1", 230, 55004, 2)):
        assert len({images[base+i].tobytes() for i in range(count)}) == count
        for i in range(3):
            marker = nodes[51+i]
            assert list(nodes).index(51+i) > list(nodes).index(38+6*i)
            assert position(marker, "20", layout) == 4 + pitch*i and position(marker, "21", layout) == 68
            for j in range(6):
                node = nodes[33+6*i+j]
                assert position(node, "20", layout) == 4 + pitch*i + dial.box(j)[0]
                assert position(node, "21", layout) == 68 + dial.box(j)[1]
    for base, count in ranges[2:]:
        assert len({images[base+i].size for i in range(count)}) == 1
        for i in range(count):
            if base == 55600:
                continue
            image = images[base+i]
            box = image.getchannel("A").point(lambda a: 255 if a > 100 else 0).getbbox()
            if box:
                assert 0 not in box and box[2] < image.width and box[3] < image.height, base+i
    assert not images[55600].getbbox() and images[55637].getpixel((4, 4))[0] > 200
    assert not images[55092].getbbox() and images[55093].getbbox()


def main():
    archive = PAYLOAD / (NAME + "_ALL_Images.zip")
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
        assert len(images) == len(db.namelist()) and all(im.mode == "RGBA" for im in images.values())
    nodes = check_layout(images)
    check_images(nodes, images)
    shown = EMPTY | {51: 55078, 52: 55089, 53: 55065}
    for model, lit in ((33, 22), (39, 33), (45, 11)):
        blades(shown, model, 55006, 6, lit)
    shown.update(enumerate((55101, 55102, 55114, 55101, 55108, 55101, 55104, 55108, 55113), 54))
    shown.update(enumerate((55223, 55279, 55201, 55344, 55222, 55337), 63))
    shown.update(enumerate((55642, 55644, 55651, 55620, 55648, 55640, 55641, 55623, 55646, 55649, 55651, 55622), 69))
    previews(PAYLOAD.parents[1], nodes, images, shown)
    shown |= {31: 55380, 32: 55384, 51: 55070, 52: 55073, 53: 55054, 82: 55133, 67: 55210, 68: 55210}
    shown.update(enumerate((55141, 55134, 55134, 55105, 55108, 55114), 57))
    shown.update({65: 55356, 66: 55304})
    for model, lit in ((33, 14), (39, 17), (45, 10)):
        blades(shown, model, 55006, 6, lit)
    (PAYLOAD.parents[1] / "diesel").mkdir(exist_ok=True)
    previews(PAYLOAD.parents[1] / "diesel", nodes, images, shown)
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
