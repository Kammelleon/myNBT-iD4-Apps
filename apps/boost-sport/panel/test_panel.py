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
    assert models.pop(7) == 55601
    states = tree.findall(".//toolbarHmiState")
    assert [len(s.findall("components/image")) for s in states] == [26, 58]
    assert states[0].find(".//button[@action='22']").get("imageModel") == "7"
    assert tree.find(".//hmiAction[@id='22']").get("target") == states[1].get("id")
    assert all(s.find(".//button[@action='21']").get("imageModel") == "30" for s in states)
    assert set(models) == set(range(31, 57)) | set(range(200, 258))
    for node in tree.findall(".//image"):
        props = {int(p.get("id")): p.get("value") for p in node.findall(".//property")}
        index = models.pop(int(node.get("model")))
        w, h = images[index].size
        assert (w, h) == (int(props[9]), int(props[10]))
        assert 4 <= int(props[20]) <= 1028 - w and 8 <= int(props[21]) <= 382 - h
    assert not models


def check_levels(images, base, colors, tilt, gap, rpm=False):
    for level in range(len(colors)+1):
        image = images[base+level]
        pitch = (image.width-tilt+gap) / len(colors)
        for i, color in enumerate(colors):
            x = int((i+.5)*pitch + (tilt-gap)/2)
            off = "3a1216" if rpm and i >= 30 else "1a1f27"
            expected = bytes.fromhex(color if i < level else off)
            assert image.getpixel((x, image.height//2)) == (*expected, 255), (base, level, i)


def check_tracks(images):
    check_levels(images, 55100, ["f2f4f7"]*22 + ["81c4ff"]*8 + ["e7222e"]*10, 8, 3, True)
    check_levels(images, 55300, ["16588e"]*15 + ["2f8ae0"]*15, 6, 3)
    check_levels(images, 55622, ["f2f4f7"]*34 + ["81c4ff"]*6, 8, 3)
    assert images[55672].getbbox() == (0, 93, 21, 96)
    for base in (55672, 55688):
        for i in range(1, 17):
            assert images[base+i].getbbox() == (0, 96-6*i, 21, 96)
    for base in (55711, 55844):
        assert not images[base+121].getbbox()
        assert len({images[base+i].tobytes() for i in range(133)}) == 133
    for base, color in zip((55200, 55233, 55266), ("16588e", "81c4ff", "e7222e")):
        check_levels(images, base, [color]*32, 0, 2)


def main():
    archive = PAYLOAD / "BoostSport_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert len(db.namelist()) == 617 and db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))).convert("RGBA") for n in db.namelist()}
    check_layout(images)
    check_tracks(images)
    for base in (55001, 55017, 55029, 55045):
        assert all(images[base+i].getbbox() for i in range(11))
        x, y, right, bottom = images[base+10].getbbox()
        assert right-x > 2*(bottom-y)
        assert not images[base+11].getbbox()
    for base, width in ((55013, 56), (55041, 36)):
        starts = [images[base+i].getbbox()[0] for i in range(4)]
        assert starts == [starts[0]+width*i for i in range(4)]
    assert len({images[i].tobytes() for i in range(55160, 55172)}) == 12
    # the two full-size images carry captions only: a filled edge would show against iDrive's background
    for base in (55000, 55600):
        alpha = images[base].getchannel("A")
        assert images[base].size == (1024, 374) and alpha.histogram()[0] > 0.95 * 1024 * 374
        assert not any(alpha.crop(box).getbbox() for box in ((0, 0, 1024, 4), (0, 370, 1024, 374), (0, 0, 4, 374)))
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
