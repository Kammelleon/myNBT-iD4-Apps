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
from ring import Compass

EMPTY = {200: 55000, 201: 55001, 253: 55666, 254: 55712, 255: 55728, 256: 55731}
EMPTY.update({202+i: 55002+27*i for i in range(6)})
EMPTY.update(dict.fromkeys(range(208, 229), 55164))
for i in range(6):
    for j in range(3):
        EMPTY[229+3*i+j] = (55606 if i < 2 else 55622) + (15, 10, 11)[j]
        EMPTY[247+i] = 55664 if i % 3 == 0 else 55665

PAYLOAD = ROOT / "build/g-force/page-gauges/payload"


def check_layout(images):
    tree = ET.parse(PAYLOAD / "GForce.xml")
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    states = tree.findall(".//toolbarHmiState")
    assert [len(s.findall("components/image")) for s in states] == [57]
    assert [b.get("action") for b in states[0].findall("toolbarComponents/button")] == ["21"]
    assert states[0].find(".//button[@action='21']").get("imageModel") == "30"
    assert models == EMPTY and set(models) == set(range(200, 257))
    assert check_places(tree, models, images) == set(range(200, 247)) - {201}
    nodes = {int(node.get("model")): node for node in tree.findall(".//image")}
    assert list(nodes)[:2] == [200, 201]
    return nodes


def check_ring(nodes, images):
    ring = Compass()
    for sector in range(6):
        node = nodes[202+sector]
        x, y = ring.bounds(sector)[:2]
        assert position(node, "20", "0") == x+6 and position(node, "21", "1") == y+26
        for state in range(27):
            image = images[55002+sector*27+state]
            for i in range(12):
                a, b = [round(sum(axis)/16) for axis in zip(*ring.blade(sector*12+i))]
                r, g, blue, alpha = image.getpixel((a-x, b-y))
                distance = abs(i - (state-8))
                assert (alpha > 200) == (distance <= 7)
                assert (min(r, g, blue) > 220) == (distance == 0)


def check_dot(nodes, images):
    assert not images[55164].getbbox()
    for i in range(441):
        image = images[55165+i]
        assert image.size == (92, 92)
        assert image.getbbox() == (3*(i%21), 3*(i//21), 32+3*(i%21), 32+3*(i//21))
    for model in range(208, 229):
        assert (position(nodes[model], "20", "0") - 130) % 63 == 0
        assert (position(nodes[model], "21", "1") - 150) % 63 == 0
    for base in (55666, 55697):
        assert len({images[base+i].tobytes() for i in range(31)}) == 31


def main():
    archive = PAYLOAD / "GForce_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
        assert len(images) == len(db.namelist()) and all(im.mode == "RGBA" for im in images.values())
    assert set(images) == set(range(55000, 55734))
    nodes = check_layout(images)
    check_ring(nodes, images)
    check_dot(nodes, images)
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
