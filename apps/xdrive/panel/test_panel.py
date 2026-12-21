# SPDX-License-Identifier: GPL-3.0-only
# verify both layouts and compose a preview from installed PNGs and sample bytes
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from layout_check import check_places, position
import split_screen

PAYLOAD = ROOT / "build/xdrive/page/payload"


def check():
    archive = PAYLOAD / "XDrive_ALL_Images.zip"
    assert archive.stat().st_size < 300000
    with ZipFile(archive) as db:
        assert len(db.namelist()) == 25 and db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))).convert("RGBA") for n in db.namelist()}
    assert set(images) == set(range(55000, 55025))
    for start, end, size in ((0, 2, (226, 340)), (2, 6, (420, 48)), (6, 10, (226, 48)), (10, 13, (554, 312)),
                             (13, 25, (34, 64))):
        assert {images[55000+i].size for i in range(start, end)} == {size}
        assert len({images[55000+i].tobytes() for i in range(start, end)}) == end-start
    assert images[55010].getbbox() is None and images[55024].getbbox() is None
    # the front light adds to the rear one
    rear, both = (images[i].getchannel("A") for i in (55011, 55012))
    assert rear.getbbox() and both.getbbox() and both.histogram() != rear.histogram() and ImageChops.subtract(rear, both).getbbox() is None
    tree = ET.parse(PAYLOAD / "XDrive.xml")
    nodes = tree.findall(".//*[@id]")
    ids = [node.get("id") for node in nodes if node.tag != "property"]
    assert len(ids) == len(set(ids))
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    # the car comes from the head unit, so it is the one model looked up outside the page's images
    native = tree.find(".//imageIdModel[@id='240']")
    assert models.pop(240) == 59414 and native.get("preinst") == "true"
    assert [m.get("id") for m in tree.findall(".//imageIdModel[@preinst='true']")] == ["30", "240"]
    assert [models[i] for i in range(200, 210)] == [55000, 55002, 55006, 55008, 55010] + [55024]*2 + [55023]*3
    images[59414] = Image.new("RGBA", (554, 312))
    models[240] = 59414
    assert check_places(tree, models, images) == {240, *range(200, 210)}
    order = [int(node.get("model")) for node in tree.findall(".//image")]
    assert order.index(240) < order.index(204)
    assert [b.get("action") for b in tree.findall(".//toolbarComponents/button")] == ["21"]
    return tree, images


# the page's own images only: the car itself is not part of this repository
def preview(tree, images, selected, split=False):
    screen = Image.new("RGBA", (split_screen.WIDTH if split else 1024, 374), "#070b10")
    for node in tree.findall(".//image"):
        model = int(node.get("model"))
        x, y = (position(node, key, str(int(split))) for key in ("20", "21"))
        if model != 240 and x != split_screen.HIDDEN:
            screen.alpha_composite(images[selected[model-200]], (x-4, y-8))
    return screen.convert("RGB")


def number(text):
    return [55013 + "0123456789- ".index(x) for x in text.rjust(5)]


if __name__ == "__main__":
    tree, images = check()
    if "--preview" in sys.argv:
        full = preview(tree, images, [55000, 55003, 55007, 55008, 55012] + number("986"))
        full.save(ROOT / "docs/images/xdrive.png")
        split = preview(tree, images, [55000, 55004, 55006, 55009, 55011] + number("0"), True)
        split.save(ROOT / "build/xdrive/split.png")
    print("xDrive full and split layouts and 25 installed images verified")
