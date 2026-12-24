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
SPLIT = {32, 70, *range(33, 61)}
EMPTY = {31: 55000, 32: 55004, 70: 55312}
for start, cells in ((33, 4), (43, 4), (53, 3)):
    end = start+2*cells
    EMPTY.update({end: 55170, end+1: 55210})
    for first, base in ((start, 55010), (start+cells, 55080)):
        EMPTY.update({first+i: base+(11 if i else 10) for i in range(cells)})
for start in (61, 64, 67):
    EMPTY.update({start: 55115, start+1: 55116, start+2: 55116})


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
    assert x[33] == x[43] == x[53]
    for base, gap, shift in ((55010, x[34]-x[33], 25), (55045, x[34]-x[33], 25), (55080, x[38]-x[39], 0)):
        masks = [images[base+i].getchannel("A").point(lambda a: 255 if a > 125 else 0)
                 for i in range(35 if shift else 25)]
        for dot in masks[15:25]:
            right = dot.crop((gap, 0, dot.width, dot.height))
            for digit in masks[shift:shift+10]:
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
        55026, 55037, 55036, 55021, 55085, 55082, 55096, 55091, 55192, 55274,
        55011, 55018, 55011, 55021, 55080, 55089, 55081, 55091, 55203, 55306,
        55025, 55043, 55039, 55083, 55088, 55095, 55181, 55240,
        55107, 55109, 55116, 55113, 55105, 55106, 55111, 55114, 55116, 55312
    ), 31))
    preview(nodes, images, "0", shown).save(BUILD / "bars-full.png")
    preview(nodes, images, "1", shown).save(BUILD / "bars-split.png")
    diesel = dict(enumerate((
        55320, 55324,
        55026, 55037, 55036, 55021, 55085, 55082, 55096, 55091, 55185, 55253,
        55011, 55011, 55018, 55010, 55080, 55085, 55082, 55081, 55187, 55261,
        55026, 55043, 55040, 55091, 55091, 55091, 55180, 55210,
        55107, 55109, 55116, 55113, 55105, 55106, 55111, 55114, 55116, 55312
    ), 31))
    preview(nodes, images, "0", diesel).save(BUILD / "bars-diesel-full.png")
    preview(nodes, images, "1", diesel).save(BUILD / "bars-diesel-split.png")
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
