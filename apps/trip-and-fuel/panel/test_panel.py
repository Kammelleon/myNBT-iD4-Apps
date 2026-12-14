# SPDX-License-Identifier: GPL-3.0-only
# verify the built Trip and Fuel layout, its single flag action and every installed image
import io
from pathlib import Path
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

PAYLOAD = Path(__file__).resolve().parents[3] / "build/trip-and-fuel/page/payload"


def check_layout(images):
    tree = ET.parse(PAYLOAD / "TripAndFuel.xml")
    nodes = tree.findall(".//*[@id]")
    ids = [node.get("id") for node in nodes if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    states = tree.findall(".//toolbarHmiState")
    assert [len(s.findall("components/image")) for s in states] == [40]
    assert [b.get("action") for b in states[0].findall(".//button")] == ["21"]
    assert states[0].find(".//button[@action='21']").get("imageModel") == "30"
    assert set(models) == set(range(31, 71))
    for node in tree.findall(".//image"):
        props = {int(p.get("id")): p.get("value") for p in node.findall(".//property")}
        index = models.pop(int(node.get("model")))
        w, h = images[index].size
        assert (w, h) == (int(props[9]), int(props[10]))
        assert 4 <= int(props[20]) <= 1028 - w and 8 <= int(props[21]) <= 382 - h
    assert not models


def check_images(images):
    for lit in range(41):
        for i in range(40):
            x = 9+17*i
            tank = ("e7222e" if i < 5 else "f2f4f7") if i < lit else ("3a1216" if i < 5 else "1a1f27")
            assert images[55113+lit].getpixel((x, 10)) == (*bytes.fromhex(tank), 255)
            for blue in range(lit+1):
                expected = "81c4ff" if i < blue else "f2f4f7" if i < lit else "1a1f27"
                bar = images[55154+lit*(lit+1)//2+blue]
                assert bar.getpixel((x, 10)) == (*bytes.fromhex(expected), 255)
    for base in (55001, 55024, 55047, 55070, 55093):
        assert all(images[base+i].getbbox() for i in range(11)) and not images[base+11].getbbox()
        if base != 55093:
            assert all(images[base+i].getbbox() for i in range(12, 22)) and not images[base+22].getbbox()
    assert images[55000].size == (1024, 374)
    assert images[55000].getchannel("A").histogram()[0] > 0.94 * 1024 * 374


def main():
    archive = PAYLOAD / "TripAndFuel_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert len(db.namelist()) == 1015 and db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))).convert("RGBA") for n in db.namelist()}
    check_layout(images)
    check_images(images)
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
