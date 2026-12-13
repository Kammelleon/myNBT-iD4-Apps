# SPDX-License-Identifier: GPL-3.0-only
# verify the built Classic layout, its default state and every installed image
import io
from pathlib import Path
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

PAYLOAD = Path(__file__).resolve().parents[3] / "build/boost-sport/page/payload"


def check_layout(images):
    tree = ET.parse(PAYLOAD / "BoostSport.xml")
    nodes = tree.findall(".//*[@id]")
    ids = [node.get("id") for node in nodes if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    assert not tree.findall(".//raImageModel")
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    assert set(models) == set(range(31, 61))
    for node in tree.findall(".//image"):
        props = {int(p.get("id")): p.get("value") for p in node.findall(".//property")}
        index = models.pop(int(node.get("model")))
        w, h = images[index].size
        assert (w, h) == (int(props[9]), int(props[10]))
        assert 4 <= int(props[20]) <= 1028 - w and 8 <= int(props[21]) <= 382 - h
    assert not models


def check_tracks(images):
    for base, levels in ((55100, 25), (55130, 20)):
        widths = []
        for i in range(levels+1):
            image = images[base+i]
            y = image.height//2
            widths.append(sum(max(image.getpixel((x, y))[:3]) > 150 for x in range(image.width)))
        assert all(a < b for a, b in zip(widths, widths[1:]))
    for base in (55200, 55400):
        for i in range(162):
            image = images[base+i]
            white = [x for x in range(image.width) if min(image.getpixel((x, 10))[:3]) > 245]
            tip = ((image.width-3) * (i-1) + 80)//160
            assert white == ([] if not i else list(range(tip, tip+3)))


def main():
    archive = PAYLOAD / "BoostSport_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert len(db.namelist()) == 435 and db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))).convert("RGBA") for n in db.namelist()}
    check_layout(images)
    check_tracks(images)
    for base in (55001, 55013, 55025, 55040):
        assert all(images[base+i].getbbox() for i in range(11))
        assert not images[base+11].getbbox()
    assert len({images[i].tobytes() for i in range(55160, 55172)}) == 12
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
