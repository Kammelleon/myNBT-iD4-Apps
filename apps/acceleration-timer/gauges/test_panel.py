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
from slanted import LIGHT, m_color

EMPTY = {200: 55600, 201: 55606, 202: 55750, 203: 55751, 204: 55762, 205: 55762, 206: 55773, 207: 55774, 208: 55774}
EMPTY.update({209+i: 55612+8*i for i in range(16)})
for row in range(3):
    for column, base in enumerate((55775, 55798)):
        for i, glyph in enumerate((10, 11, 11, 22)):
            EMPTY[225+8*row+4*column+i] = base+glyph

PAYLOAD = ROOT / "build/acceleration-timer/page-gauges/payload"


def check_layout(images):
    tree = ET.parse(PAYLOAD / "AccelerationTimer.xml")
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    states = tree.findall(".//toolbarHmiState")
    assert [len(s.findall("components/image")) for s in states] == [49]
    assert [b.get("action") for b in states[0].findall("toolbarComponents/button")] == ["21"]
    assert states[0].find(".//button[@action='21']").get("imageModel") == "30"
    assert models == EMPTY and set(models) == set(range(200, 249))
    assert check_places(tree, models, images) == {*range(201, 209), *range(217, 225)}
    nodes = {int(node.get("model")): node for node in tree.findall(".//image")}
    assert list(nodes)[:2] == [200, 201]
    return nodes


def check_bands(nodes, images):
    for layout, band, start, base in (("0", Band(1010, 34), 209, 55612), ("1", Band(676, 34), 217, 55676)):
        for sector in range(8):
            left, top, right, bottom = band.box(sector)
            node = nodes[start+sector]
            assert position(node, "20", layout) == left+8 and position(node, "21", layout) == 260
            for state in range(8):
                image = images[base+8*sector+state]
                assert image.size == (right-left, 34) and bottom-top == 34
                for i in range(6):
                    index = sector*6+i
                    for y in (2, 17, 31):
                        x = round((index+.35)*band.pitch + (34-y)*.6) - left
                        r, g, b, alpha = image.getpixel((x, y))
                        if i >= state:
                            assert alpha < 60
                            continue
                        assert alpha > 220
                        if i+1 == state:
                            assert min(r, g, b) > 225
                        else:
                            color = m_color(index/47)
                            assert max(abs(p-q) for p, q in zip((r, g, b), color)) < 45


def check_images(images):
    for base, width in ((55600, 1024), (55606, 690)):
        group = [images[base+i] for i in range(6)]
        assert all(image.size == (width, 374) for image in group)
        assert len({image.tobytes() for image in group}) == 6
        for image in group:
            assert image.getchannel("A").histogram()[0] > width*374*.8
    for base, count in ((55740, 12), (55752, 11), (55763, 12), (55775, 12), (55787, 11), (55798, 12), (55810, 11)):
        group = [images[base+i] for i in range(count)]
        assert len({image.size for image in group}) == 1
        assert len({image.tobytes() for image in group}) == count
        assert not group[-1].getbbox()
    for i in range(10):
        for base in (55798, 55810):
            colors = images[base+i].getcolors()
            count, color = max((n, c) for n, c in colors if c[3] > 240)
            assert count > 100 and max(abs(p-q) for p, q in zip(color, LIGHT)) < 5


def main():
    archive = PAYLOAD / "AccelerationTimer_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
        assert len(images) == len(db.namelist()) and all(im.mode == "RGBA" for im in images.values())
    assert set(images) == set(range(55600, 55821))
    nodes = check_layout(images)
    check_bands(nodes, images)
    check_images(images)
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
