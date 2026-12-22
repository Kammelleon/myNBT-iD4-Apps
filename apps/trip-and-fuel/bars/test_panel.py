# SPDX-License-Identifier: GPL-3.0-only
# verify installed images, blade states and positions against the page's blank and sample models
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from band import Band
from dial import BLADES
from layout_check import check_places, position
from slanted import FINE, m_color

BUILD = ROOT / "build/trip-and-fuel"
PAYLOAD = BUILD / "page-bars/payload"
STATES = BLADES + 2
FIRST = 31
SPLIT = {31, *range(33, 76)}
EMPTY = (
    55000, 55001, 55140, 55141, 55141, 55141, 55142, 55160, 55161, 55162, 55165,
    55010, 55018, 55026, 55034, 55042, 55050, 55180, 55181, 55181, 55192, 55197,
    55060, 55068, 55076, 55084, 55092, 55100, 55108, 55116, 55210, 55211, 55233, 55232,
    55210, 55211, 55211, 55242, 55210, 55211, 55211, 55211, 55211, 55211, 55248,
    55270, 55271, 55271, 55282, 55270, 55271, 55271, 55270, 55271, 55271, 55282, 55306)
SAMPLE = (
    55000, 55001, 55134, 55132, 55136, 55141, 55144, 55156, 55154, 55162, 55165,
    55017, 55025, 55033, 55037, 55042, 55050, 55179, 55181, 55181, 55186, 55193,
    55067, 55075, 55083, 55089, 55092, 55100, 55108, 55116, 55201, 55200, 55235, 55230,
    55206, 55204, 55211, 55243, 55204, 55201, 55203, 55204, 55211, 55211, 55251,
    55285, 55294, 55294, 55300, 55262, 55268, 55271, 55261, 55262, 55271, 55277, 55306)


def check_bar(images, nodes, bar, model, base, left, top, layouts):
    for sector in range(bar.sectors):
        x0 = bar.box(sector)[0]
        for layout in layouts:
            assert position(nodes[model+sector], "20", layout) == left + x0 + 4
            assert position(nodes[model+sector], "21", layout) == top + 8
        frames = [images[base + sector*STATES + i] for i in range(STATES)]
        assert len({im.size for im in frames}) == 1 and frames[0].getbbox() is None
        for state, frame in enumerate(frames):
            for i in range(BLADES):
                index = sector*BLADES+i
                x = round(sum(p[0] for p in bar.blade(index)) / (4*FINE)) - x0
                r, g, b, a = frame.getpixel((x, bar.height//2))
                if i >= state:
                    assert a == 0
                elif i+1 == state:
                    assert min(r, g, b) > 225 and a > 240
                else:
                    color = m_color(index / (bar.count-1))
                    assert a > 240 and max(abs(p-q) for p, q in zip((r, g, b), color)) < 48


def preview(images, nodes, layout, width):
    page = Image.new("RGBA", (width, 374), "black")
    for model, node in nodes.items():
        x, y = position(node, "20", layout), position(node, "21", layout)
        image = images[SAMPLE[model-FIRST]]
        assert image.size == images[EMPTY[model-FIRST]].size
        if x < 2000:
            page.alpha_composite(image, (x-4, y-8))
    return page


def main():
    archive = PAYLOAD / "TripAndFuel_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
    assert all(im.mode == "RGBA" for im in images.values())
    tree = ET.parse(PAYLOAD / "TripAndFuel.xml")
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892 and models == dict(enumerate(EMPTY, FIRST))
    assert len(models) == len(SAMPLE) < 58
    assert check_places(tree, models, images) == SPLIT
    nodes = {int(node.get("model")): node for node in tree.findall(".//image")}
    assert list(nodes)[:2] == [FIRST, FIRST+1]
    check_bar(images, nodes, Band(384, 26, sectors=6), 42, 55010, 292, 60, "01")
    check_bar(images, nodes, Band(676, 26), 53, 55060, 4, 216, "01")
    for start, count in ((55162, 3), (55193, 7), (55233, 9), (55242, 6), (55248, 12)):
        group = [images[start+i] for i in range(count)]
        assert len({im.size for im in group}) == 1 and len({im.tobytes() for im in group}) == count
    preview(images, nodes, "0", 1024).save(BUILD / "bars-full.png")
    preview(images, nodes, "1", 690).save(BUILD / "bars-split.png")
    print(len(images), "installed images verified for", len(models), "components")


if __name__ == "__main__":
    main()
