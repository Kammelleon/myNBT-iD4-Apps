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
from art import BARS

BUILD = ROOT / "build/boost-and-torque"
PAYLOAD = BUILD / "page-bars/payload"
EMPTY = {200: 55000, 201: 55004}
SPLIT = {201}
for start, unit in ((202, 55172), (223, 55180)):
    EMPTY.update({start+i: 55010+8*i for i in range(16)})
    EMPTY.update(zip(range(start+16, start+21), (55150, 55151, 55151, 55151, unit)))
    SPLIT.update(range(start+8, start+21))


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
                    assert a > 225 and max(abs(p-q) for p, q in zip((r, g, b), color)) < 48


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
    archive = PAYLOAD / "BoostAndTorque_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
    assert all(im.mode == "RGBA" for im in images.values())
    tree = ET.parse(PAYLOAD / "BoostAndTorque.xml")
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert 30 not in models
    assert models == EMPTY and len(models) < 58
    assert check_places(tree, models, images) == SPLIT
    nodes = tree.findall(".//image")
    assert [int(node.get("model")) for node in nodes[:2]] == [200, 201]
    check_bar(images, BARS[0], 55010)
    check_bar(images, BARS[1], 55074)
    for first in (55000, 55004):
        assert len({images[first+i].tobytes() for i in range(4)}) == 4
    shown = EMPTY.copy()
    for model, glyphs in ((202, (55153, 55164, 55170, 55151, 55174)), (223, (55145, 55142, 55140, 55151, 55182))):
        for i in range(16):
            shown[model+i] += min(max(31-6*(i % 8), 0), 7)
        shown.update(zip(range(model+16, model+21), glyphs))
    preview(nodes, images, "0", shown).save(BUILD / "bars-full.png")
    preview(nodes, images, "1", shown).save(BUILD / "bars-split.png")
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
