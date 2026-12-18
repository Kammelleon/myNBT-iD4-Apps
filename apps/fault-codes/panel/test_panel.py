# SPDX-License-Identifier: GPL-3.0-only
# verify the built Fault codes layout, its toolbar button per unit and every installed image
import io
from pathlib import Path
import sys
import tempfile
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build"), str(Path(__file__).parent)]
from layout import (Panel, BASE, BLANK, DETAIL, DETAIL_SPLIT, INDEX, MAX_FAULTS, NAMES, OVERVIEW, OVERVIEW_SPLIT, ROW_NAMES,
                    ROW_STATUS, SMALL, SPLIT_BACKDROP, STATUS_IMAGES, TEXT, TEXT_CELLS, TOOLBAR, TOOLBAR_SIZE, UNIT,
                    unit_names)
from layout_check import check_places

FIRST_CELL, LAST_CELL = INDEX, SPLIT_BACKDROP - 1
UNITS = len(unit_names())
# the images before the first tick: the overview with nothing in it
ROWS = range(ROW_NAMES, ROW_NAMES + UNITS)


def initial_image(model):
    if model == UNIT or model in ROWS:
        return NAMES + UNITS + 1
    if model in range(ROW_STATUS, ROW_STATUS + UNITS):
        return STATUS_IMAGES + 3
    if TEXT <= model < TEXT + TEXT_CELLS:
        return SMALL
    return BASE + BLANK


def check_layout(xml, images):
    tree = ET.parse(xml)
    nodes = tree.findall(".//*[@id]")
    ids = [node.get("id") for node in nodes if node.tag != "property"]
    assert len(set(ids)) == len(ids)
    models = {int(m.get("id")): int(m.get("imageId")) for m in tree.findall(".//imageIdModel")}
    assert [models.pop(m) for m in (28, 29, 30)] == [TOOLBAR + i for i in range(UNITS)]
    states = tree.findall(".//toolbarHmiState")
    # iDrive draws the first 60 images of a page: the page's cells and the toolbar's icons
    assert [len(s.findall("components/image")) for s in states] == [60 - UNITS]
    buttons = states[0].findall(".//button")
    assert [(b.get("id"), b.get("action"), b.get("imageModel")) for b in buttons] == [
        (str(101 + i), str(21 + i), str(28 + i)) for i in range(UNITS)]
    assert set(models) == set(range(31, SPLIT_BACKDROP + 1))
    assert models[31] == OVERVIEW == 55000 and models[SPLIT_BACKDROP] == OVERVIEW_SPLIT == 56000
    assert all(models[m] == initial_image(m) for m in range(FIRST_CELL, LAST_CELL + 1))
    assert check_places(tree, models, images) == set(range(FIRST_CELL, LAST_CELL + 1)) | {SPLIT_BACKDROP}


def check_images(images):
    assert all(images[BASE+i].getbbox() for i in range(18) if i != BLANK)
    assert not images[BASE+BLANK].getbbox()
    assert len({images[BASE+i].tobytes() for i in range(18)}) == 18
    assert unit_names() == ["DME", "EGS", "DSC"]
    for i in range(len(unit_names()) + 1):
        assert images[NAMES+i].getbbox() and images[NAMES+i].size[0] == 150
    assert not images[NAMES+len(unit_names())+1].getbbox()
    lit = NAMES + len(unit_names()) + 2
    assert all(images[lit+i].getbbox() and images[lit+i].size == (150, 44) for i in range(len(unit_names())))
    assert all(images[lit+i].tobytes() != images[NAMES+i].tobytes() for i in range(len(unit_names())))
    assert lit + len(unit_names()) <= SMALL
    assert not images[SMALL].getbbox()
    assert all(images[SMALL+i].getbbox() for i in range(1, 95))
    assert len({images[SMALL+i].tobytes() for i in range(95)}) == 95
    assert not images[STATUS_IMAGES+3].getbbox()
    icons = [images[TOOLBAR+i] for i in range(len(unit_names()))]
    assert all(i.size == (TOOLBAR_SIZE, TOOLBAR_SIZE) and i.getbbox() for i in icons)
    assert len({i.tobytes() for i in icons}) == len(icons)
    assert all(images[STATUS_IMAGES+i].getbbox() and images[STATUS_IMAGES+i].size == (330, 44) for i in range(3))
    assert len({images[STATUS_IMAGES+i].tobytes() for i in range(4 + MAX_FAULTS)}) == 4 + MAX_FAULTS
    for full, split in ((OVERVIEW, OVERVIEW_SPLIT), (DETAIL, DETAIL_SPLIT)):
        assert images[full].size == (1024, 374) and images[split].size == (690, 374)
        assert images[full].getchannel("A").histogram()[0] > 0.9 * 1024 * 374


def main():
    import idrive_page
    with tempfile.TemporaryDirectory() as folder:
        xml = Path(folder) / "FaultCodes.xml"
        frames = list(Panel().generate(xml))
        images = {i: Image.open(io.BytesIO(png)).convert("RGBA") for i, png in frames}
        check_layout(xml, images)
        check_images(images)
        archive = Path(folder) / "FaultCodes_ALL_Images.zip"
        idrive_page.build_images(archive, frames)
        with ZipFile(archive) as db:
            assert len(db.namelist()) == len(images) == 196 and db.testzip() is None
    print(len(images), "installed images verified")


if __name__ == "__main__":
    main()
