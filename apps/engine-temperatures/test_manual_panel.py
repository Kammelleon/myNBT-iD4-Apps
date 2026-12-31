# SPDX-License-Identifier: GPL-3.0-only
# verify the built pages for a manual gearbox: their images, models and places in both layouts
import io
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check
from layout_check import check_places

BUILD = ROOT / "build/engine-temperatures"
# the images, the last model and the models that only the full layout has
STYLES = {
    "basic": ([(55001, 55012), (55037, 55167), (55199, 55211), (55229, 55351), (55355, 55356), (55500, 55503)], 229,
              {200, 205, 210, 215, 226, 227, 228, 229}),
    "gauges": ([(55004, 55051), (55084, 55119), (55144, 55173), (55500, 55503)], 239,
               {200, 236, 237, 238, 239}),
    "bars": ([(55010, 55057), (55100, 55141), (55174, 55191), (55500, 55503)], 236,
             {200, 220, 233, 234, 235, 236}),
}


def check_style(style, ranges, last, full_only):
    payload = BUILD / f"page-{style}-manual/payload"
    with ZipFile(payload / "Temperatures_ALL_Images.zip") as db:
        images = {int(Path(n).stem): Image.open(io.BytesIO(db.read(n))) for n in db.namelist()}
    assert set(images) == {i for first, end in ranges for i in range(first, end + 1)}
    for first in (55500, 55502):
        assert images[first].size == images[first+1].size and images[first].tobytes() != images[first+1].tobytes()
    tree = ET.parse(payload / "Temperatures.xml")
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert models.pop(30) == 56892
    assert set(models) == set(range(200, last + 1)) and models[200] == 55500
    assert check_places(tree, models, images) == set(models) - full_only


def main():
    for style, expected in STYLES.items():
        check_style(style, *expected)
    check(BUILD / "page-classic-manual/payload", "Temperatures", range(55500, 55566), 30)
    print("Temperatures for a manual gearbox verified")


if __name__ == "__main__":
    main()
