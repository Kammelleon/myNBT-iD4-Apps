# SPDX-License-Identifier: GPL-3.0-only
# check the installed blade images and compose both layouts with the host test readings
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from layout_check import check_places, position
from art import BAR

BUILD = ROOT / "build/tuning-health"
PAYLOAD = BUILD / "page-bars/payload"
SPLIT = {32, 80, *range(33, 71)}
EMPTY = {31: 55000, 32: 55004, 80: 55312}
for start, cells in ((33, 4), (47, 3), (59, 3)):
    end = start+2*cells
    EMPTY.update({end+4: 55170, end+5: 55210})
    for first, base, count in ((start, 55010, cells), (start+cells, 55036, cells), (end, 55036, 4)):
        EMPTY.update({first+i: base+(11 if i else 10) for i in range(count)})
for start in (71, 74, 77):
    EMPTY.update({start: 55098, start+1: 55099, start+2: 55099})


def check_track(images):
    assert not images[55210].getbbox()
    for k in range(101):
        marker = images[55211+k]
        x = round(8+BAR.span*k/100)
        for y, dx in ((2, 23), (41, -1)):
            r, g, b, a = marker.getpixel((x+dx, y))
            assert r > 210 and g < 60 and b < 60 and a > 225
    for lit in range(37):
        for i in range(36):
            x = int(sum(p[0] for p in BAR.blade(i))/16)
            r, g, b, a = images[55170+lit].getpixel((x, 14))
            if i >= lit:
                assert a == 0
            elif i == lit-1:
                assert min(r, g, b, a) > 225
            else:
                assert a > 225 and b > g > r


def check_decimals(nodes, images):
    x = {int(n.get("model")): position(n, "20", "0") for n in nodes}
    for model, base in ((35, 55010), (39, 55036), (43, 55062)):
        gap = x[model-1] - x[model]
        masks = [images[base+i].getchannel("A").point(lambda a: 255 if a > 125 else 0) for i in range(26)]
        for dot in masks[16:]:
            right = dot.crop((gap, 0, dot.width, dot.height))
            for digit in masks[:10]:
                assert not ImageChops.multiply(right, digit).getbbox()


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
    archive = PAYLOAD / "TuningHealth_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
    assert all(im.mode == "RGBA" for im in images.values())
    tree = ET.parse(PAYLOAD / "TuningHealth.xml")
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    assert models == EMPTY and len(models) < 58
    assert check_places(tree, models, images) == SPLIT
    nodes = tree.findall(".//image")
    assert [int(node.get("model")) for node in nodes[:2]] == [31, 32]
    check_track(images)
    check_decimals(nodes, images)
    shown = dict(enumerate((
        55000, 55004,
        55011, 55012, 55027, 55021, 55041, 55038, 55053, 55047, 55040, 55036, 55052, 55046, 55192, 55274,
        55011, 55018, 55011, 55036, 55045, 55037, 55045, 55046, 55047, 55047, 55203, 55306,
        55014, 55018, 55026, 55039, 55044, 55052, 55037, 55036, 55052, 55048, 55181, 55240,
        55090, 55092, 55099, 55096, 55088, 55089, 55094, 55097, 55099, 55312
    ), 31))
    preview(nodes, images, "0", shown).save(BUILD / "bars-full.png")
    preview(nodes, images, "1", shown).save(BUILD / "bars-split.png")
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
