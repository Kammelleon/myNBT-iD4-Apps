# SPDX-License-Identifier: GPL-3.0-only
# verify both layouts and compose a preview from installed PNGs and sample bytes
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from layout_check import check_places, position
import split_screen

PAYLOAD = ROOT / "build/xdrive/page/payload"


def check():
    archive = PAYLOAD / "XDrive_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert len(db.namelist()) == 27 and db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))).convert("RGBA") for n in db.namelist()}
    assert set(images) == set(range(55000, 55027))
    assert {images[i].size for i in range(55001, 55010)} == {(672, 374)}
    assert {images[i].size for i in range(55010, 55027)} == {(21, 40)}
    assert len({im.tobytes() for im in images.values()}) == 27
    tree = ET.parse(PAYLOAD / "XDrive.xml")
    nodes = tree.findall(".//*[@id]")
    ids = [node.get("id") for node in nodes if node.tag != "property"]
    assert len(ids) == len(set(ids))
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    assert [models[i] for i in range(200, 226)] == [55000, 55001] + [55026]*24
    assert check_places(tree, models, images) == set(range(201, 226))
    assert [b.get("action") for b in tree.findall(".//toolbarComponents/button")] == ["21"]
    return tree, images


def preview(tree, images, tile, statuses, split=False):
    screen = Image.new("RGBA", (split_screen.WIDTH if split else 1024, 374), "#070b10")
    selected = [55000, tile] + [55010 + int(x, 16) for x in "0F1BD00F14800F14B0" + statuses]
    for node in tree.findall(".//image"):
        i = int(node.get("model")) - 200
        x, y = (position(node, key, str(int(split))) for key in ("20", "21"))
        if x != split_screen.HIDDEN:
            screen.alpha_composite(images[selected[i]], (x-4, y-8))
    return screen.convert("RGB")


if __name__ == "__main__":
    tree, images = check()
    if "--preview" in sys.argv:
        preview(tree, images, 55004, "012001").save(ROOT / "docs/images/xdrive.png")
        preview(tree, images, 55006, "00E801", True).save(ROOT / "build/xdrive/split.png")
    print("xDrive full and split layouts and 27 installed images verified")
