# SPDX-License-Identifier: GPL-3.0-only
# verify the built Trip Cost package and draw a trip with known amounts
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from layout_check import check_places
from panel_preview import previews

PAYLOAD = ROOT / "build/trip-cost/page/payload"
LAST = 55183
# 28.95 €, 8.4 €/100 km now, 9.3 on average, 312 km, 20.0 l, 8.07 € an hour, 34.80 € to fill up, 1.45 €/l
TRIP = {32: 55009, 33: 55003, 36: 55022, 37: 55006, 38: 55032, 40: 55040, 42: 55110, 43: 55056, 45: 55062,
        47: 55049, 48: 55048, 49: 55050, 53: 55047, 54: 55049, 57: 55059, 59: 55032, 61: 55036, 62: 55031,
        63: 55028, 64: 55027, 66: 55044, 67: 55024, 68: 55071, 69: 55086, 70: 55075, 72: 55151}


def main():
    archive = PAYLOAD / "TripCost_ALL_Images.zip"
    assert archive.stat().st_size < 900000
    with ZipFile(archive) as db:
        assert db.testzip() is None
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))).convert("RGBA") for n in db.namelist()}
    assert set(images) == set(range(55000, LAST + 1))
    tree = ET.parse(PAYLOAD / "TripCost.xml")
    ids = [node.get("id") for node in tree.findall(".//*[@id]") if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert [models.pop(model) for model in (30, 28, 29)] == [56892, 55181, 55182]
    page = tree.find(".//toolbarHmiState[@id='10']")
    assert [b.get("action") for b in page.findall("toolbarComponents/button")] == ["21", "22", "23"]
    assert set(models) == set(range(31, 73))
    hidden = {31, 42, *range(53, 68)}
    assert check_places(tree, models, images) == set(models) - hidden
    # every image a model can show has the size of the one it starts with
    for base in (55001, 55024, 55047, 55070):
        for first, last in ((0, 11), (12, 22)):
            assert len({images[base+i].size for i in range(first, last + 1)}) == 1
            assert all(images[base+i].getbbox() for i in range(first, last)) and not images[base+last].getbbox()
    for first, last in ((55093, 55133), (55134, 55174), (55175, 55176), (55177, 55178), (55179, 55180)):
        assert len({images[i].size for i in range(first, last + 1)}) == 1
    nodes = {int(node.get("model")): node for node in tree.findall(".//image")}
    previews(PAYLOAD.parent, nodes, images, models | TRIP)
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
