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
from PIL import ImageChops, ImageFilter

PAYLOAD = ROOT / "build/boost-and-torque/page/payload"
NAME = "BoostAndTorque"
EMPTY = {31: 55000, 32: 55002}
for first in (33, 41):
    EMPTY.update({first+i: 55004+i*8 for i in range(8)})
EMPTY.update({i: 55078 if i in (54, 56) else 55079 for i in range(49, 78)})


def check_layout(images):
    tree = ET.parse(PAYLOAD / (NAME + ".xml"))
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models == EMPTY and check_places(tree, models, images) == set(models)
    page = tree.find(".//hmiState[@id='10']")
    assert page.get("text") == "Boost and Torque" and not page.findall("components/label")
    assert page.find("optionComponents/button").get("action") == "901"
    assert len(tree.findall(".//radiobutton")) == 3
    nodes = {int(node.get("model")): node for node in page.findall("components/image")}
    assert list(nodes)[:2] == [31, 32] and len(nodes) == 47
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
    assert set(images) == set(range(55000, 55081))
    dial = Dial(344)
    check_blades(images, dial, 55004)
    assert len({images[55000+i].tobytes() for i in range(4)}) == 4
    glyphs = [images[i] for i in range(55068, 55081)]
    assert len({g.size for g in glyphs}) == 1 and len({g.tobytes() for g in glyphs}) == 13
    assert not glyphs[11].getbbox()
    for layout, lefts in (("0", (112, 568)), ("1", (0, 346))):
        for i, left in enumerate(lefts):
            assert position(nodes[31+i], "20", layout) == left+4
            assert position(nodes[31+i], "21", layout) == 26
            for j in range(8):
                node = nodes[33+8*i+j]
                assert position(node, "20", layout) == left+4+dial.box(j)[0]
                assert position(node, "21", layout) == 26+dial.box(j)[1]
    check_clearance(dial, images)


def check_clearance(dial, images):
    ink = Image.new("L", (344, 344))
    for sector in range(8):
        box = dial.box(sector)
        for state in range(1, 7):
            head = images[55004+sector*8+state].getchannel("A")
            layer = Image.new("L", ink.size)
            layer.paste(head, box)
            ink = ImageChops.lighter(ink, layer)
    ink = ink.point(lambda a: 255 if a > 200 else 0).filter(ImageFilter.MaxFilter(5))
    for base in range(55000, 55004):
        brightness = images[base].convert("L")
        backdrop = ImageChops.multiply(brightness, images[base].getchannel("A")).point(lambda v: 255 if v > 60 else 0)
        assert not ImageChops.multiply(ink, backdrop).getbbox(), base


def main():
    archive = PAYLOAD / (NAME + "_ALL_Images.zip")
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
        assert len(images) == len(db.namelist()) and all(im.mode == "RGBA" for im in images.values())
    nodes = check_layout(images)
    check_images(nodes, images)
    shown = EMPTY | {53: 55073, 54: 55070, 55: 55068, 56: 55079, 57: 55076, 58: 55070, 59: 55069, 60: 55080}
    for model in (33, 41):
        blades(shown, model, 55004, 8, 31)
    previews(PAYLOAD.parents[1], nodes, images, shown)
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
