# SPDX-License-Identifier: GPL-3.0-only
# verify installed images, layout and missing readings against the page models
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from layout_check import check_places, position
from band import Band
from dial import Dial
from panel_preview import blades, previews

EMPTY = {31: 55000, 32: 55002, 47: 55120, 48: 55123, 49: 55173, 50: 55177, 62: 55213}
EMPTY.update({33+i: 55004+8*i for i in range(14)})
EMPTY.update(dict.fromkeys(range(51, 58), 55190))
EMPTY[56] = 55189
for model, base, cells in ((58, 55201, 4), (63, 55221, 2), (65, 55233, 3), (68, 55233, 3),
                           (71, 55233, 6), (77, 55255, 4), (81, 55255, 3), (84, 55255, 4)):
    EMPTY.update({model+i: base+(11 if i else 10) for i in range(cells)})

PAYLOAD = ROOT / "build/trip-and-fuel/page-gauges/payload"


def check_layout(images):
    tree = ET.parse(PAYLOAD / "TripAndFuel.xml")
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    states = tree.findall(".//toolbarHmiState")
    assert [len(s.findall("components/image")) for s in states] == [57]
    assert [b.get("action") for b in states[0].findall("toolbarComponents/button")] == ["21"]
    assert states[0].find(".//button[@action='21']").get("imageModel") == "30"
    assert models == EMPTY and set(models) == set(range(31, 88))
    assert check_places(tree, models, images) == set(range(31, 77)) - {32}
    nodes = {int(node.get("model")): node for node in tree.findall(".//image")}
    assert list(nodes)[:2] == [31, 32]
    return nodes


def check_scales(nodes, images):
    for dial, model, base, x, y in ((Dial(320), 33, 55004, 2, 26), (Band(320, 24, sectors=6), 41, 55068, 352, 176)):
        for sector in range(dial.sectors):
            left, top = dial.box(sector)[:2]
            node = nodes[model+sector]
            for layout in "01":
                assert position(node, "20", layout) == x+left+4
                assert position(node, "21", layout) == y+top+8
            for state in range(8):
                image = images[base+8*sector+state]
                assert image.size == images[base+8*sector].size
                for i in range(6):
                    a, b = [int(sum(axis)/16) for axis in zip(*dial.blade(6*sector+i))]
                    r, g, blue, alpha = image.getpixel((a-left, b-top))
                    if state == i+1:
                        assert min(r, g, blue) > 220 and alpha > 220
                    elif i < state:
                        assert alpha > 220
                        if model == 41 and not sector and i < 5:
                            assert blue > g > r
                            dark = images[55000].getpixel((x+a, y+b))
                            assert dark[2] > dark[0]
                    else:
                        assert alpha < 160


def check_units(images):
    for base, count in ((55000, 2), (55002, 2), (55116, 7), (55123, 50), (55173, 4), (55177, 2), (55213, 8)):
        group = [images[base+i] for i in range(count)]
        assert len({image.size for image in group}) == 1
        assert len({image.tobytes() for image in group}) == count
    for base in (55179, 55201, 55221, 55233, 55255, 55277, 55299):
        count = 12 if base in (55201, 55221, 55299) else 22
        for i in range(count):
            assert images[base+i].size == images[base].size
            assert bool(images[base+i].getbbox()) == (i != 11)
    for digit in range(10):
        red = images[55299+digit]
        assert red.size == images[55221+digit].size
        assert any(r > 200 and g < 80 and b < 80 and a > 220 for _, (r, g, b, a) in red.getcolors())


def sample():
    shown = EMPTY.copy()
    blades(shown, 33, 55004, 8, 23)
    blades(shown, 41, 55068, 6, 21)
    shown.update({47: 55116, 48: 55150, 52: 55188, 53: 55195, 56: 55190})
    shown.update(enumerate((
        55205, 55203, 55207, 55212, 55215, 55227, 55225,
        55234, 55233, 55253, 55239, 55237, 55244, 55237, 55234, 55236, 55237, 55244, 55244,
        55279, 55288, 55288, 55294, 55257, 55263, 55266, 55256, 55257, 55266, 55272
    ), 58))
    return shown


def main():
    archive = PAYLOAD / "TripAndFuel_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
        assert len(images) == len(db.namelist()) and all(im.mode == "RGBA" for im in images.values())
    assert set(images) == set(range(55000, 55311))
    nodes = check_layout(images)
    check_scales(nodes, images)
    check_units(images)
    previews(PAYLOAD.parents[1], nodes, images, sample())
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
