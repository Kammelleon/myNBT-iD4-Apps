# SPDX-License-Identifier: GPL-3.0-only
# check the installed blade images and compose both layouts with the host test readings
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from layout_check import check_places, position
from art import AIR, BARS

BUILD = ROOT / "build/engine-temperatures"
PAYLOAD = BUILD / "page-bars/payload"
SPLIT = set(range(201, 220)) | set(range(232, 244))
EMPTY = {200: 55000, 201: 55002, 220: 55174, 221: 55209, 231: 55227}
EMPTY.update(dict.fromkeys(range(222, 226), 55210))
EMPTY.update(dict.fromkeys(range(226, 231), 55223))
for first in (232, 236, 240):
    EMPTY.update(zip(range(first, first+4), (55110, 55111, 55111, 55136)))
EMPTY.update({244: 55160, 245: 55161, 246: 55161})
BANDS = ((202, 55010, 6, 17), (208, 55010, 6, 20), (214, 55010, 6, 13), (247, 55058, 5, 13))
for first, base, count, _ in BANDS:
    EMPTY.update({first+i: base+8*i for i in range(count)})


def check_bar(images, bar, base):
    for sector in range(bar.sectors):
        left = bar.box(sector)[0]
        states = [images[base+8*sector+i] for i in range(8)]
        assert len({im.size for im in states}) == 1 and not states[0].getbbox()
        for state, image in enumerate(states[1:], 1):
            for i in range(6):
                blade = 6*sector+i
                x = int(sum(p[0] for p in bar.blade(blade))/16) - left
                r, g, b, a = image.getpixel((x, bar.height//2))
                if i >= state:
                    assert not a
                elif i == state-1:
                    assert min(r, g, b, a) > 225
                else:
                    color = bar.color(blade/(bar.count-1))
                    assert a > 225 and max(abs(p-q) for p, q in zip((r, g, b), color)) < 48, (blade, r, g, b, a, color)


def preview(nodes, images, layout, shown):
    page = Image.new("RGBA", (1024, 374), "black")
    for node in nodes:
        x, y = position(node, "20", layout), position(node, "21", layout)
        model = int(node.get("model"))
        assert images[shown[model]].size == images[EMPTY[model]].size
        if x < 2000:
            page.alpha_composite(images[shown[model]], (x-4, y-8))
    return page if layout == "0" else page.crop((0, 0, 690, 374))


def main():
    archive = PAYLOAD / "Temperatures_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
    assert all(im.mode == "RGBA" for im in images.values())
    tree = ET.parse(PAYLOAD / "Temperatures.xml")
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    assert models == EMPTY and len(models) < 58
    assert check_places(tree, models, images) == SPLIT
    nodes = tree.findall(".//image")
    assert [int(node.get("model")) for node in nodes[:2]] == [200, 201]
    check_bar(images, BARS[0], 55010)
    check_bar(images, AIR, 55058)
    shown = EMPTY | {220: 55176, 232: 55109, 233: 55106, 235: 55137, 236: 55101, 237: 55100, 238: 55108,
                     239: 55138, 240: 55108, 241: 55104, 243: 55137, 244: 55158, 245: 55153}
    for model, base, count, lit in BANDS:
        for i in range(count):
            shown[model+i] = base+8*i+min(max(lit-6*i, 0), 7)
    preview(nodes, images, "0", shown).save(BUILD / "bars-full.png")
    preview(nodes, images, "1", shown).save(BUILD / "bars-split.png")
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
